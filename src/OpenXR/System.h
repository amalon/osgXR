// SPDX-License-Identifier: LGPL-2.1-only
// Copyright (C) 2021 James Hogan <james@albanarts.com>

#ifndef OSGXR_OPENXR_SYSTEM
#define OSGXR_OPENXR_SYSTEM 1

#include "Instance.h"

#include <osg/DisplaySettings>
#include <osg/ref_ptr>

#include <cassert>
#include <algorithm>
#include <vector>

namespace osgXR {

namespace OpenXR {

class System
{
    public:

        // Alternate view dimensions
        typedef enum {
            ALTVIEW_MAIN = 0,
            ALTVIEW_FOVEATED,
            ALTVIEW_COUNT
        } Alt;

        System(Instance *instance, XrSystemId systemId) :
            _instance(instance),
            _systemId(systemId)
        {
        }

        // Error checking

        bool check(XrResult result, const char *actionMsg) const
        {
            return _instance->check(result, actionMsg);
        }

        // Conversions

        Instance *getInstance()
        {
            return _instance;
        }
        const Instance *getInstance() const
        {
            return _instance;
        }

        XrInstance getXrInstance() const
        {
            return _instance->getXrInstance();
        }

        XrSystemId getXrSystemId() const
        {
            return _systemId;
        }

        // Queries

        void getProperties() const;

        const char *getSystemName() const
        {
            if (!_readProperties)
                getProperties();
            return _systemName;
        }

        bool getOrientationTracking() const
        {
            if (!_readProperties)
                getProperties();
            return _orientationTracking;
        }

        bool getPositionTracking() const
        {
            if (!_readProperties)
                getProperties();
            return _positionTracking;
        }

        bool getUserPresence() const
        {
            if (!_readProperties)
                getProperties();
            return _userPresence;
        }

        bool getFoveatedRendering() const
        {
            if (!_readProperties)
                getProperties();
            return _foveatedRendering;
        }

        bool getHandTracking() const
        {
            if (!_readProperties)
                getProperties();
            return _handTracking;
        }

        class ViewConfiguration
        {

            public:

                ViewConfiguration(const System *system, XrViewConfigurationType type) :
                    _system(system),
                    _type(type)
                {
                }

                XrViewConfigurationType getType() const
                {
                    return _type;
                }

                // Queries

                class View
                {

                    public:

                        struct Viewport
                        {
                            uint32_t x;
                            uint32_t y;
                            uint32_t width[ALTVIEW_COUNT];
                            uint32_t height[ALTVIEW_COUNT];
                            uint32_t arrayIndex;
                        };

                        /// Construct an empty view ready for tiling.
                        View()
                        {
                        }

                        /// Construct a non-empty view.
                        View(uint32_t recommendedWidth,
                             uint32_t recommendedHeight,
                             uint32_t recommendedSamples = 1,
                             uint32_t recommendedArraySize = 1) :
                            _recommendedSamples(recommendedSamples),
                            _recommendedArraySize(recommendedArraySize)
                        {
                            for (unsigned int alt = 0; alt < ALTVIEW_COUNT; ++alt)
                            {
                                _recommendedWidth[alt] = recommendedWidth;
                                _recommendedHeight[alt] = recommendedHeight;
                            }
                        }

                        /// Construct a view from OpenXR.
                        View(const XrViewConfigurationView &view) :
                            _recommendedSamples(view.recommendedSwapchainSampleCount),
                            _recommendedArraySize(1),
                            _maxWidth(view.maxImageRectWidth),
                            _maxHeight(view.maxImageRectHeight),
                            _maxSamples(view.maxSwapchainSampleCount)
                        {
                            for (unsigned int alt = 0; alt < ALTVIEW_COUNT; ++alt)
                            {
                                _recommendedWidth[alt] = view.recommendedImageRectWidth;
                                _recommendedHeight[alt] = view.recommendedImageRectHeight;
                            }
                        }

                        /// Set alternate dimensions from an XR view config.
                        void setAlt(unsigned int alt,
                                    const XrViewConfigurationView &view)
                        {
                            assert(alt < ALTVIEW_COUNT);
                            _recommendedWidth[alt] = view.recommendedImageRectWidth;
                            _recommendedHeight[alt] = view.recommendedImageRectHeight;
                        }

                        /// Only allow specified alternate views.
                        void filterAlt(uint32_t altMask)
                        {
                            if (!(altMask & (1u << ALTVIEW_FOVEATED)))
                            {
                                // If foveation disabled, fall back to main
                                _recommendedWidth[ALTVIEW_FOVEATED] = _recommendedWidth[ALTVIEW_MAIN];
                                _recommendedHeight[ALTVIEW_FOVEATED] = _recommendedHeight[ALTVIEW_MAIN];
                            }
                            else if (!(altMask & (1u << ALTVIEW_MAIN)))
                            {
                                // If main disabled, fall back to foveation
                                _recommendedWidth[ALTVIEW_MAIN] = _recommendedWidth[ALTVIEW_FOVEATED];
                                _recommendedHeight[ALTVIEW_MAIN] = _recommendedHeight[ALTVIEW_FOVEATED];
                            }
                        }

                        /// Combine widths to allow for all alternates.
                        uint32_t getRecommendedWidthMax() const
                        {
                            uint32_t w = 0;
                            for (auto altW: _recommendedWidth)
                                w = std::max(w, altW);
                            return w;
                        }

                        uint32_t getRecommendedWidth(unsigned int alt) const
                        {
                            assert(alt < ALTVIEW_COUNT);
                            return _recommendedWidth[alt];
                        }

                        void setRecommendedWidth(uint32_t width)
                        {
                            for (unsigned int alt = 0; alt < ALTVIEW_COUNT; ++alt)
                                _recommendedWidth[alt] = width;
                        }

                        /// Combine heights to allow for all alternates.
                        uint32_t getRecommendedHeightMax() const
                        {
                            uint32_t h = 0;
                            for (auto altH: _recommendedHeight)
                                h = std::max(h, altH);
                            return h;
                        }

                        uint32_t getRecommendedHeight(unsigned int alt) const
                        {
                            assert(alt < ALTVIEW_COUNT);
                            return _recommendedHeight[alt];
                        }

                        void setRecommendedHeight(uint32_t height)
                        {
                            for (unsigned int alt = 0; alt < ALTVIEW_COUNT; ++alt)
                                _recommendedHeight[alt] = height;
                        }

                        uint32_t getRecommendedArraySize() const
                        {
                            return _recommendedArraySize;
                        }

                        uint32_t getRecommendedSamples() const
                        {
                            return _recommendedSamples;
                        }

                        uint32_t getMaxWidth() const
                        {
                            return _maxWidth;
                        }

                        uint32_t getMaxHeight() const
                        {
                            return _maxHeight;
                        }

                        uint32_t getMaxSamples() const
                        {
                            return _maxSamples;
                        }

                        /**
                         * Align up the recommended width & height.
                         * If the result exceeds the maximum, align down
                         * instead.
                         * @param mask Mask of low bits that must be zero in
                         *             width and height e.g. 0x1f.
                         */
                        void alignSize(uint32_t mask)
                        {
                            for (unsigned int alt = 0; alt < ALTVIEW_COUNT; ++alt)
                            {
                                // Align up
                                _recommendedWidth[alt] = (_recommendedWidth[alt] + mask) & ~mask;
                                _recommendedHeight[alt] = (_recommendedHeight[alt] + mask) & ~mask;
                                // But if result exceeds max, align down
                                if (_maxWidth && _recommendedWidth[alt] > _maxWidth)
                                    _recommendedWidth[alt] = _maxWidth & ~mask;
                                if (_maxHeight && _recommendedHeight[alt] > _maxHeight)
                                    _recommendedHeight[alt] = _maxHeight & ~mask;
                            }
                        }

                        /// Convert straight to a viewport struct
                        operator struct Viewport() const
                        {
                            struct Viewport vp;
                            vp.x = 0;
                            vp.y = 0;
                            for (unsigned int alt = 0; alt < ALTVIEW_COUNT; ++alt)
                            {
                                vp.width[alt] = _recommendedWidth[alt];
                                vp.height[alt] = _recommendedHeight[alt];
                            }
                            vp.arrayIndex = 0;
                            return vp;
                        }

                        /// Tile another view horizontally after this one
                        struct Viewport tileHorizontally(const View &other)
                        {
                            struct Viewport vp;
                            vp.x = getRecommendedWidthMax();
                            vp.y = 0;
                            for (unsigned int alt = 0; alt < ALTVIEW_COUNT; ++alt)
                            {
                                vp.width[alt] = other._recommendedWidth[alt];
                                vp.height[alt] = other._recommendedHeight[alt];
                            }
                            vp.arrayIndex = 0;

                            setRecommendedWidth(vp.x + other.getRecommendedWidthMax());
                            setRecommendedHeight(std::max(getRecommendedHeightMax(),
                                                          other.getRecommendedHeightMax()));
                            _recommendedArraySize = 1;
                            return vp;
                        }

                        /// Tile another view as a new layer
                        struct Viewport tileLayered(const View &other)
                        {
                            struct Viewport vp;
                            vp.x = 0;
                            vp.y = 0;
                            for (unsigned int alt = 0; alt < ALTVIEW_COUNT; ++alt)
                            {
                                vp.width[alt] = other._recommendedWidth[alt];
                                vp.height[alt] = other._recommendedHeight[alt];
                            }
                            vp.arrayIndex = _recommendedArraySize++;

                            setRecommendedWidth(std::max(getRecommendedWidthMax(),
                                                         other.getRecommendedWidthMax()));
                            setRecommendedHeight(std::max(getRecommendedHeightMax(),
                                                          other.getRecommendedHeightMax()));
                            return vp;
                        }

                    protected:

                        uint32_t _recommendedWidth[ALTVIEW_COUNT]{};
                        uint32_t _recommendedHeight[ALTVIEW_COUNT]{};
                        uint32_t _recommendedSamples{1};
                        uint32_t _recommendedArraySize{0};
                        uint32_t _maxWidth{0};
                        uint32_t _maxHeight{0};
                        uint32_t _maxSamples{0};
                };

                typedef std::vector<View> Views;
                const Views &getViews() const;

                typedef std::vector<XrEnvironmentBlendMode> EnvBlendModes;
                const EnvBlendModes &getEnvBlendModes() const;

            protected:

                bool check(XrResult result, const char *actionMsg) const
                {
                    return _system->getInstance()->check(result, actionMsg);
                }

                const System *_system;
                XrViewConfigurationType _type;

                // Views
                mutable bool _readViews{false};
                mutable Views _views;

                // Environment blend modes
                mutable bool _readEnvBlendModes{false};
                mutable EnvBlendModes _envBlendModes;
        };

        typedef std::vector<ViewConfiguration> ViewConfigurations;
        const ViewConfigurations &getViewConfigurations() const;
        const ViewConfiguration *getViewConfiguration(XrViewConfigurationType type) const;

    protected:

        // System data
        Instance *_instance;
        XrSystemId _systemId;

        // Properties
        mutable char _systemName[XR_MAX_SYSTEM_NAME_SIZE]{};
        mutable bool _readProperties{false};
        mutable bool _orientationTracking{false};
        mutable bool _positionTracking{false};
        mutable bool _userPresence{false};
        mutable bool _foveatedRendering{false};
        mutable bool _handTracking{false};

        // View configurations
        mutable bool _readViewConfigurations{false};
        mutable ViewConfigurations _viewConfigurations;

};

} // osgXR::OpenXR

} // osgXR

#endif
