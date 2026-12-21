// SPDX-License-Identifier: LGPL-2.1-only
// Copyright (C) 2021 James Hogan <james@albanarts.com>

#include <openxr/openxr.h>

#include <osg/Texture2D>
#include <osg/Texture2DArray>

#include <cassert>

#include "Swapchain.h"

using namespace osgXR::OpenXR;

Swapchain::Swapchain(osg::ref_ptr<Session> session,
                     const System::ViewConfiguration::View &view,
                     XrSwapchainUsageFlags usageFlags,
                     int64_t format) :
    _session(session),
    _width(view.getRecommendedWidthMax()),
    _height(view.getRecommendedHeightMax()),
    _samples(view.getRecommendedSamples()),
    _arraySize(view.getRecommendedArraySize()),
    _format(format)
{
    XrSwapchainCreateInfo createInfo{ XR_TYPE_SWAPCHAIN_CREATE_INFO };
    createInfo.usageFlags = usageFlags;
    createInfo.format = format;
    createInfo.sampleCount = _samples;
    createInfo.width = _width;
    createInfo.height = _height;
    createInfo.faceCount = 1;
    createInfo.arraySize = _arraySize;
    createInfo.mipCount = 1;

    auto verifyData = _session->startVerifyContext();
    bool switchContext = _session->shouldSwitchContext();
    auto restoreAction = _session->getRestoreAction();
    if (switchContext)
        _session->makeCurrent();

    // GL context must not be bound in another thread
    check(xrCreateSwapchain(getXrSession(), &createInfo, &_swapchain),
          "create OpenXR swapchain");

    if (restoreAction == Session::CONTEXT_RESTORE)
        _session->makeCurrent();
    else if (switchContext || restoreAction == Session::CONTEXT_RELEASE)
        _session->releaseContext();
    _session->endVerifyContext("xrCreateSwapchain", verifyData);
}

Swapchain::~Swapchain()
{
    if (_session->valid() && valid())
    {
        // GL context must not be bound in another thread
        auto verifyData = _session->startVerifyContext();
        check(xrDestroySwapchain(_swapchain),
              "destroy OpenXR swapchain");
        _session->endVerifyContext("xrDestroySwapchain", verifyData);
    }
}

const Swapchain::ImageTextures &Swapchain::getImageTextures() const
{
    if (!_readImageTextures)
    {
        // Enumerate the images
        uint32_t imageCount;
        // GL context must not be bound in another thread
        auto verifyData = _session->startVerifyContext();
        if (check(xrEnumerateSwapchainImages(_swapchain, 0, &imageCount, nullptr),
                  "count OpenXR swapchain images"))
        {
            if (imageCount)
            {
                std::vector<XrSwapchainImageOpenGLKHR> images(imageCount, { XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR });
                if (check(xrEnumerateSwapchainImages(_swapchain, images.size(), &imageCount,
                                                     (XrSwapchainImageBaseHeader *)images.data()),
                          "enumerate OpenXR swapchain images"))
                {
                    for (auto image: images)
                        _imageTextures.push_back(image.image);
                }
            }
        }
        _session->endVerifyContext("xrEnumerateSwapchainImages", verifyData);

        _readImageTextures = true;
    }

    return _imageTextures;
}

osg::ref_ptr<osg::Texture> Swapchain::getImageOsgTexture(unsigned int index) const
{
    if (_imageOsgTextures.empty())
    {
        getImageTextures();
        _imageOsgTextures.resize(_imageTextures.size());
    }

    assert(index < _imageOsgTextures.size());
    if (!_imageOsgTextures[index].valid())
    {
        // Create an OSG texture out of it
        osg::Texture *texture;
        unsigned int contextID = _session->getWindow()->getState()->getContextID();
        if (getArraySize() > 1)
        {
            osg::Texture2DArray *tex2da = new osg::Texture2DArray;
            tex2da->setTextureSize(getWidth(),
                                    getHeight(),
                                    getArraySize());
            tex2da->setTextureObject(contextID, new osg::Texture::TextureObject(tex2da, _imageTextures[index], GL_TEXTURE_2D_ARRAY));
            texture = tex2da;
        }
        else
        {
            osg::Texture2D *tex2d = new osg::Texture2D;
            tex2d->setTextureSize(getWidth(),
                                    getHeight());
            tex2d->setTextureObject(contextID, new osg::Texture::TextureObject(tex2d, _imageTextures[index], GL_TEXTURE_2D));
            texture = tex2d;
        }
        texture->setInternalFormat(getFormat());
        // Disable mipmapping
        texture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::NEAREST);

        _imageOsgTextures[index] = texture;
    }

    return _imageOsgTextures[index];
}

int Swapchain::acquireImage() const
{
    // Acquire a swapchain image
    uint32_t imageIndex;
    int ret = -1;

    // GL context must not be bound in another thread
    auto verifyData = _session->startVerifyContext();
    bool restoreContext = _session->shouldRestoreContext();
    if (check(xrAcquireSwapchainImage(_swapchain, nullptr, &imageIndex),
              "acquire swapchain image"))
    {
        ret = imageIndex;
    }

    if (restoreContext)
        _session->makeCurrent();
    _session->endVerifyContext("xrAcquireSwapchainImage", verifyData);

    return ret;
}

bool Swapchain::waitImage(XrDuration timeoutNs) const
{
    // Wait on the swapchain image
    XrSwapchainImageWaitInfo waitInfo{ XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO };
    waitInfo.timeout = timeoutNs; // 100ms

    // GL context must not be bound in another thread
    auto verifyData = _session->startVerifyContext();
    bool restoreContext = _session->shouldRestoreContext();
    bool ret = check(xrWaitSwapchainImage(_swapchain, &waitInfo),
                     "wait for swapchain image");

    if (restoreContext)
        _session->makeCurrent();
    _session->endVerifyContext("xrWaitSwapchainImage", verifyData);

    return ret;
}

void Swapchain::releaseImage() const
{
    // Release the swapchain image
    // GL context must not be bound in another thread
    auto verifyData = _session->startVerifyContext();
    bool restoreContext = _session->shouldRestoreContext();
    if (check(xrReleaseSwapchainImage(_swapchain, nullptr),
              "release OpenXR swapchain image"))
        _released = true;

    if (restoreContext)
        _session->makeCurrent();
    _session->endVerifyContext("xrReleaseSwapchainImage", verifyData);
}
