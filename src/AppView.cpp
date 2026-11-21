// SPDX-License-Identifier: LGPL-2.1-only
// Copyright (C) 2024 James Hogan <james@albanarts.com>

#include "AppView.h"

#include <osg/ViewportIndexed>

#include <cassert>

using namespace osgXR;

AppView::AppView(XRState *state,
                 osgViewer::GraphicsWindow *window,
                 osgViewer::View *osgView) :
    View(window, osgView),
    _state(state)
{
}

void AppView::init()
{
    _state->initAppView(this);
    _valid = true;
}

AppView::~AppView()
{
    destroy();
}

void AppView::destroy()
{
    if (_valid)
        _state->destroyAppView(this);
    _valid = false;
}

void AppView::setCamFlags(osg::Camera* cam, View::Flags flags)
{
    auto it = _camFlags.find(cam);
    if (it == _camFlags.end())
        _camFlags.emplace(cam, flags);
    else
        it->second = (View::Flags)(it->second | flags);
}

View::Flags AppView::getCamFlagsAndDrop(osg::Camera* cam)
{
    auto it = _camFlags.find(cam);
    if (it == _camFlags.end())
        return View::CAM_NO_BITS;
    View::Flags ret = it->second;
    _camFlags.erase(it);
    return ret;
}

class ViewportIndexedAlt : public osg::ViewportIndexed
{
    public:
        template <typename VAL>
        ViewportIndexedAlt(unsigned int index,
                           VAL x, VAL y,
                           VAL width[OpenXR::System::ALTVIEW_COUNT],
                           VAL height[OpenXR::System::ALTVIEW_COUNT])
            : osg::ViewportIndexed(index, x, y, width[0], height[0])
        {
            for (unsigned int alt = 0; alt < OpenXR::System::ALTVIEW_COUNT; ++alt)
            {
                _widthAlt[alt] = width[alt];
                _heightAlt[alt] = height[alt];
            }
        }

        void setAlt(unsigned int alt)
        {
            assert(alt < OpenXR::System::ALTVIEW_COUNT);
            width() = _widthAlt[alt];
            height() = _heightAlt[alt];
        }

    protected:
        value_type _widthAlt[OpenXR::System::ALTVIEW_COUNT];
        value_type _heightAlt[OpenXR::System::ALTVIEW_COUNT];
};

void AppView::setupIndexedViewports(osg::StateSet *stateSet,
                                    const std::vector<uint32_t> &viewIndices,
                                    uint32_t width, uint32_t height,
                                    View::Flags flags)
{
    for (uint32_t i = 0; i < viewIndices.size(); ++i)
    {
        XRState::XRView *xrView = _state->getView(viewIndices[i]);
        uint32_t x = 0;
        uint32_t y = 0;
        uint32_t w[OpenXR::System::ALTVIEW_COUNT];
        uint32_t h[OpenXR::System::ALTVIEW_COUNT];
        for (unsigned int alt = 0; alt < OpenXR::System::ALTVIEW_COUNT; ++alt)
        {
            w[alt] = width;
            h[alt] = height;
        }
        if (flags & View::CAM_MVR_FIXED_WIDTH_BIT) {
            if (_state->getSwapchainMode() == Settings::SwapchainMode::SWAPCHAIN_SINGLE) {
                x = i * width / viewIndices.size();
                for (auto &wAlt: w)
                    wAlt = width / viewIndices.size();
            }
        } else {
            uint32_t swapchainWidth = xrView->getSwapchain()->getWidth();
            x = xrView->getSubImage().getX() * width / swapchainWidth;
            for (unsigned int alt = 0; alt < OpenXR::System::ALTVIEW_COUNT; ++alt)
                w[alt] = xrView->getSubImage().getWidth(alt) * width / swapchainWidth;
        }
        if (flags & View::CAM_MVR_FIXED_HEIGHT_BIT) {
            if (_state->getSwapchainMode() == Settings::SwapchainMode::SWAPCHAIN_SINGLE) {
                y = 0;
                for (auto &hAlt: h)
                    hAlt = height;
            }
        } else {
            uint32_t swapchainHeight = xrView->getSwapchain()->getHeight();
            y = xrView->getSubImage().getY() * height / swapchainHeight;
            for (unsigned int alt = 0; alt < OpenXR::System::ALTVIEW_COUNT; ++alt)
                h[alt] = xrView->getSubImage().getHeight(alt) * height / swapchainHeight;
        }
        stateSet->setAttribute(new ViewportIndexedAlt(i, x, y, w, h));
    }
}

void AppView::updateIndexedViewports(osg::StateSet *stateSet,
                                     unsigned int viewCount,
                                     unsigned int alt)
{
    for (unsigned int i = 0; i < viewCount; ++i)
    {
        auto *attr = stateSet->getAttribute(osg::StateAttribute::VIEWPORTINDEXED, i);
        auto *vp = static_cast<ViewportIndexedAlt *>(attr);
        if (vp)
            vp->setAlt(alt);
    }
}
