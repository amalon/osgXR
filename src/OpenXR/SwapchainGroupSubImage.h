// SPDX-License-Identifier: LGPL-2.1-only
// Copyright (C) 2021 James Hogan <james@albanarts.com>

#ifndef OSGXR_OPENXR_SWAPCHAIN_GROUP_SUB_IMAGE
#define OSGXR_OPENXR_SWAPCHAIN_GROUP_SUB_IMAGE 1

#include "SwapchainGroup.h"

#include <osg/ref_ptr>

#include <openxr/openxr.h>

#include <cassert>
#include <algorithm>

namespace osgXR {

namespace OpenXR {

class SwapchainGroupSubImage
{
    public:
        SwapchainGroupSubImage()
        {
            for (unsigned int alt = 0; alt < System::ALTVIEW_COUNT; ++alt)
                _width[alt] = _height[alt] = 1;
        }

        SwapchainGroupSubImage(SwapchainGroup *group,
                               const System::ViewConfiguration::View::Viewport &vp) :
            _group(group),
            _x(vp.x),
            _y(vp.y),
            _arrayIndex(vp.arrayIndex)
        {
            for (unsigned int alt = 0; alt < System::ALTVIEW_COUNT; ++alt)
            {
                _width[alt] = vp.width[alt];
                _height[alt] = vp.height[alt];
            }
        }

        // Error checking

        bool valid() const
        {
            return _group->valid();
        }

        bool depthValid() const
        {
            return _group->depthValid();
        }

        // Accessors

        const osg::ref_ptr<Instance> getInstance() const
        {
            return _group->getInstance();
        }

        osg::ref_ptr<SwapchainGroup> getSwapchainGroup() const
        {
            return _group;
        }

        uint32_t getX() const
        {
            return _x;
        }

        uint32_t getY() const
        {
            return _y;
        }

        /// Combine widths to allow for all alternates.
        uint32_t getWidthMax() const
        {
            uint32_t w = 0;
            for (auto altW: _width)
                w = std::max(w, altW);
            return w;
        }

        uint32_t getWidth(unsigned int alt) const
        {
            assert(alt < System::ALTVIEW_COUNT);
            return _width[alt];
        }

        /// Combine heights to allow for all alternates.
        uint32_t getHeightMax() const
        {
            uint32_t h = 0;
            for (auto altH: _height)
                h = std::max(h, altH);
            return h;
        }

        uint32_t getHeight(unsigned int alt) const
        {
            assert(alt < System::ALTVIEW_COUNT);
            return _height[alt];
        }

        uint32_t getArrayIndex() const
        {
            return _arrayIndex;
        }

        void getXrSubImage(XrSwapchainSubImage *out, unsigned int alt) const
        {
            out->swapchain = _group->getXrSwapchain();
            out->imageRect.offset = { (int32_t)_x, (int32_t)_y };
            out->imageRect.extent = { (int32_t)_width[alt], (int32_t)_height[alt] };
            out->imageArrayIndex = _arrayIndex;

            // Some runtimes don't correctly flip OpenGL subimage Y coordinates
            if (getInstance()->getQuirk(QUIRK_SUBIMAGE_FLIP_Y))
                out->imageRect.offset.y = _group->getHeight() - _height[alt] - _y;
        }

        void getDepthXrSubImage(XrSwapchainSubImage *out, unsigned int alt) const
        {
            out->swapchain = _group->getDepthXrSwapchain();
            out->imageRect.offset = { (int32_t)_x, (int32_t)_y };
            out->imageRect.extent = { (int32_t)_width[alt], (int32_t)_height[alt] };
            out->imageArrayIndex = _arrayIndex;
        }

    protected:
        osg::ref_ptr<SwapchainGroup> _group;
        uint32_t _x{0};
        uint32_t _y{0};
        uint32_t _width[System::ALTVIEW_COUNT];
        uint32_t _height[System::ALTVIEW_COUNT];
        uint32_t _arrayIndex{0};
};

}

}

#endif
