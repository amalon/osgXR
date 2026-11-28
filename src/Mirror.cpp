// SPDX-License-Identifier: LGPL-2.1-only
// Copyright (C) 2021 James Hogan <james@albanarts.com>

#include <osgXR/Manager>
#include <osgXR/Mirror>

#include "XRState.h"

#include <osg/PolygonMode>

using namespace osgXR;

static const std::string vertSrc =
#include "generated/Mirror.vert.h"
;
static const std::string fragSrc =
#include "generated/Mirror.frag.h"
;

static osg::ref_ptr<osg::Program> shaderProgram;
static unsigned int mirrorCount = 0;

Mirror::Mirror(Manager *manager, osg::Camera *camera) :
    _manager(manager),
    _camera(camera),
    _mirrorSettings(manager->_getSettings()->getMirrorSettings())
{
    if (!shaderProgram.valid())
    {
        auto* vertShader = new osg::Shader(osg::Shader::VERTEX, vertSrc);
        auto* fragShader = new osg::Shader(osg::Shader::FRAGMENT, fragSrc);
        auto* program = new osg::Program();
        program->addShader(vertShader);
        program->addShader(fragShader);
        program->setName("osgXR Mirror");
        shaderProgram = program;
    }
    ++mirrorCount;
}

Mirror::~Mirror()
{
    if (!--mirrorCount)
        shaderProgram = nullptr;
}

void Mirror::_init()
{
    _camera->setAllowEventFocus(false);
    _camera->setViewMatrix(osg::Matrix::identity());
    _camera->setProjectionMatrix(osg::Matrix::ortho(0, 1, 0, 1, -1, 2));

    // Find the mirror settings
    MirrorSettings *mirrorSettings = &_mirrorSettings;
    // but fall back to the manager's mirror settings
    if (mirrorSettings->getMirrorMode() == MirrorSettings::MIRROR_AUTOMATIC)
        mirrorSettings = &_manager->_getSettings()->getMirrorSettings();

    XRState *xrState = _manager->_getXrState();
    unsigned int viewCount = xrState->getViewCount();

    // Track unfilled parts of mirror
    unsigned int incompleteMask = 0x1;

    switch (mirrorSettings->getMirrorMode())
    {
    case MirrorSettings::MIRROR_NONE:
        break;
    case MirrorSettings::MIRROR_LEFT_RIGHT:
        {
            // Find what view types are provided
            unsigned int viewTypes = 0;
            for (unsigned int i = 0; i < viewCount; ++i)
                viewTypes |= xrState->getView(i)->getViewType();

            // We need at least left or right views
            if (viewTypes & View::SubView::SUBVIEW_LEFT_RIGHT_BITS)
            {
                // If only left or right view present, use full mirror
                unsigned int xScale = 0;
                float width = 1.0f;
                // If both left & right views present, split the mirror horizontally
                if ((viewTypes & View::SubView::SUBVIEW_LEFT_RIGHT_BITS)
                    == View::SubView::SUBVIEW_LEFT_RIGHT_BITS)
                {
                    xScale = 1;
                    width = 0.5f;
                    incompleteMask = 0x3;
                }
                // Draw only left or right views, including insets
                for (unsigned int i = 0; i < viewCount; ++i)
                {
                    XRState::XRView *xrView = xrState->getView(i);
                    unsigned int viewType = xrView->getViewType();
                    if (viewType & View::SubView::SUBVIEW_LEFT_RIGHT_BITS)
                    {
                        int parent = xrView->getParentViewIndex();
                        unsigned int column = (viewType & View::SubView::SUBVIEW_RIGHT_BIT) ? xScale : 0;
                        setupQuad(i, parent, column * 0.5f, width);
                        if (parent < 0)
                            incompleteMask &= ~(1u << column);
                    }
                }
                break;
            }
        }
        // Fall-through
    case MirrorSettings::MIRROR_AUTOMATIC:
        // Fall-through: Default to MIRROR_SINGLE
    case MirrorSettings::MIRROR_SINGLE:
        {
            int viewIndex = mirrorSettings->getMirrorViewIndex();
            if (viewIndex < 0 || viewIndex >= (int)viewCount)
                viewIndex = 0;

            for (unsigned int i = 0; i < viewCount; ++i)
            {
                // Draw viewIndex and overlay any inset view
                XRState::XRView *xrView = xrState->getView(i);
                int parent = xrView->getParentViewIndex();
                if ((int)i == viewIndex || parent == viewIndex)
                {
                    setupQuad(i, parent, 0.0f, 1.0f);
                    if (parent < 0)
                        incompleteMask &= ~0x1;
                }
            }
        }
        break;
    }

    // Mirror incomplete? Clear the viewport
    if (incompleteMask)
        _camera->setClearMask(GL_COLOR_BUFFER_BIT);
}

namespace {

class MirrorPreDrawCallback : public osg::Camera::DrawCallback
{
    public:

        MirrorPreDrawCallback(osg::ref_ptr<XRState> xrState,
                              osg::ref_ptr<osg::StateSet> stateSet,
                              osg::ref_ptr<osg::Uniform> posRect,
                              osg::ref_ptr<osg::Uniform> texRect,
                              unsigned int viewIndex,
                              int parentViewIndex) :
            _xrState(xrState),
            _stateSet(stateSet),
            _uniformPosRect(posRect),
            _uniformTexRect(texRect),
            _viewIndex(viewIndex),
            _parentViewIndex(parentViewIndex)
        {
            _uniformPosRect->get(_posRectFull);
        }

        void operator()(osg::RenderInfo& renderInfo) const override
        {
            const osg::FrameStamp *stamp = renderInfo.getState()->getFrameStamp();
            _stateSet->setTextureAttributeAndModes(0,
                                _xrState->getViewTexture(_viewIndex, stamp));

            // Update inset position
            if (_parentViewIndex >= 0)
            {
                auto frame = _xrState->getFrame(stamp);
                if (frame)
                {
                    // Find inset FOV scaled to mirror coordinates
                    XrFovf parentFov = frame->getViewFov(_parentViewIndex);
                    XrFovf insetFov = frame->getViewFov(_viewIndex);
                    float tanParentLeft = tan(parentFov.angleLeft);
                    float tanParentDown = tan(parentFov.angleDown);
                    float tanInsetLeft = tan(insetFov.angleLeft);
                    float tanInsetDown = tan(insetFov.angleDown);
                    float xScale = _posRectFull.z() / (tan(parentFov.angleRight) - tanParentLeft);
                    float yScale = _posRectFull.w() / (tan(parentFov.angleUp) - tanParentDown);
                    osg::Vec4 pos(_posRectFull.x() + (tanInsetLeft - tanParentLeft) * xScale,
                                  _posRectFull.y() + (tanInsetDown - tanParentDown) * yScale,
                                  (tan(insetFov.angleRight) - tanInsetLeft) * xScale,
                                  (tan(insetFov.angleUp) - tanInsetDown) * yScale);

                    // Find texture rect based on alt
                    XRState::XRView *xrView = _xrState->getView(_viewIndex);
                    unsigned int alt = frame->getAltView();
                    XRState::TextureRect rect(xrView->getSubImage(), alt);
                    osg::Vec4 tex(rect.x, rect.y, rect.width, rect.height);

                    // Update uniforms
                    _uniformPosRect->set(pos);
                    _uniformTexRect->set(tex);
                }
            }
        }

    protected:

        osg::observer_ptr<XRState> _xrState;
        osg::ref_ptr<osg::StateSet> _stateSet;
        osg::ref_ptr<osg::Uniform> _uniformPosRect;
        osg::ref_ptr<osg::Uniform> _uniformTexRect;
        osg::Vec4 _posRectFull;
        unsigned int _viewIndex;
        int _parentViewIndex;
};

class MirrorPostDrawCallback : public osg::Camera::DrawCallback
{
    public:

        MirrorPostDrawCallback(osg::ref_ptr<osg::StateSet> stateSet) :
            _stateSet(stateSet)
        {
        }

        void operator()(osg::RenderInfo& renderInfo) const override
        {
            _stateSet->removeTextureAttribute(0, osg::StateAttribute::Type::TEXTURE);
        }

    protected:

        osg::ref_ptr<osg::StateSet> _stateSet;
};

}

void Mirror::setupQuad(unsigned int viewIndex, int parentViewIndex,
                       float x, float w)
{
    XRState *xrState = _manager->_getXrState();

    if (viewIndex >= xrState->getViewCount())
        return;

    // Build an always-visible quad to draw the view texture on
    osg::ref_ptr<osg::Geode> quad = new osg::Geode;

    char name[32];
    snprintf(name, sizeof(name), "osgXR Mirror view#%u", viewIndex);
    quad->setName(name);

    quad->setCullingActive(false);

    XRState::TextureRect rect = xrState->getViewTextureRect(viewIndex);
    // Z cooordinate stores array index
    quad->addDrawable(osg::createTexturedQuadGeometry(
                                  osg::Vec3(0.0f, 0.0f, rect.arrayIndex),
                                  osg::Vec3(1.0f, 0.0f, 0.0f),
                                  osg::Vec3(0.0f, 1.0f, 0.0f),
                                  0.0f, 0.0f, 1.0f, 1.0f));

    osg::ref_ptr<osg::StateSet> state = quad->getOrCreateStateSet();
    int forceOff = osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED;
    int forceOn = osg::StateAttribute::ON | osg::StateAttribute::PROTECTED;
    state->setMode(GL_LIGHTING, forceOff);
    state->setMode(GL_DEPTH_TEST, forceOff);
    state->setMode(GL_FRAMEBUFFER_SRGB, forceOn);

    // Always use shaders, so we can dynamically control texture rect
    auto *uniformPosRect = new osg::Uniform("posRect",
                                            osg::Vec4(x, 0.0f, w, 1.0f));
    auto *uniformTexRect = new osg::Uniform("texRect",
                                            osg::Vec4(rect.x, rect.y,
                                                      rect.width, rect.height));
    state->setAttribute(shaderProgram);
    state->addUniform(new osg::Uniform("tex", 0));
    state->addUniform(uniformPosRect);
    state->addUniform(uniformTexRect);
    if (xrState->getSwapchainMode() == Settings::SWAPCHAIN_LAYERED)
        state->setDefine("OSGXR_SWAPCHAIN_LAYERED");

    _camera->addChild(quad);

    // Set a callback so we can switch the texture to the active swapchain image
    // We may as well update the uniforms here too
    auto *preDraw = new MirrorPreDrawCallback(_manager->_getXrState(), state,
                                              uniformPosRect, uniformTexRect,
                                              viewIndex, parentViewIndex);
    _camera->addPreDrawCallback(preDraw);
    _camera->addPostDrawCallback(new MirrorPostDrawCallback(state));
}
