// SPDX-License-Identifier: LGPL-2.1-only
// Copyright (C) 2021 James Hogan <james@albanarts.com>

#ifndef OSGXR_OPENXR_SWAPCHAIN
#define OSGXR_OPENXR_SWAPCHAIN 1

#include "Session.h"
#include "System.h"

#include <osg/Referenced>
#include <osg/Texture>
#include <osg/ref_ptr>

#include <openxr/openxr.h>

#include <cstdint>

namespace osgXR {

namespace OpenXR {

class Swapchain : public osg::Referenced
{
    public:

        // GL context must not be bound in another thread
        Swapchain(osg::ref_ptr<Session> session,
                  const System::ViewConfiguration::View &view,
                  XrSwapchainUsageFlags usageFlags,
                  int64_t format);
        // GL context must not be bound in another thread
        virtual ~Swapchain();

        // Error checking

        bool valid() const
        {
            return _swapchain != XR_NULL_HANDLE;
        }

        /// Find whether the swapchain has a released image.
        bool released() const
        {
            return _released;
        }

        bool check(XrResult result, const char *actionMsg) const
        {
            return _session->check(result, actionMsg);
        }

        // Conversions

        const osg::ref_ptr<Instance> getInstance() const
        {
            return _session->getInstance();
        }

        XrSession getXrSession() const
        {
            return _session->getXrSession();
        }

        XrSwapchain getXrSwapchain() const
        {
            return _swapchain;
        }

        // Accessors

        uint32_t getWidth() const
        {
            return _width;
        }

        uint32_t getHeight() const
        {
            return _height;
        }

        uint32_t getSamples() const
        {
            return _samples;
        }

        uint32_t getArraySize() const
        {
            return _arraySize;
        }

        int64_t getFormat() const
        {
            return _format;
        }

        // Queries

        typedef std::vector<GLuint> ImageTextures;
        // GL context must not be bound in another thread
        const ImageTextures &getImageTextures() const;

        osg::ref_ptr<osg::Texture> getImageOsgTexture(unsigned int index) const;

        // Operations

        // GL context must not be bound in another thread
        int acquireImage() const;
        // GL context must not be bound in another thread
        bool waitImage(XrDuration timeoutNs) const;
        // GL context must not be bound in another thread
        void releaseImage() const;

    protected:

        // Session data
        osg::ref_ptr<Session> _session;
        XrSwapchain _swapchain{XR_NULL_HANDLE};
        uint32_t _width;
        uint32_t _height;
        uint32_t _samples;
        uint32_t _arraySize;
        int64_t _format;

        // Image OpenGL textures
        mutable bool _readImageTextures{false};
        mutable ImageTextures _imageTextures;
        mutable std::vector<osg::ref_ptr<osg::Texture>> _imageOsgTextures;

        mutable bool _released{false};
};

} // osgXR::OpenXR

} // osgXR

#endif
