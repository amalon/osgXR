// SPDX-License-Identifier: LGPL-2.1-only
// Copyright (C) 2021 James Hogan <james@albanarts.com>

#ifndef OSGXR_OPENXR_QUIRKS
#define OSGXR_OPENXR_QUIRKS 1

#include <bitset>

namespace osgXR {

namespace OpenXR {

class Instance;

typedef enum Quirk {
    /**
     * This quirk indicates that the GLX context may be assumed to be current by
     * certain XR calls.
     * The affected calls are:
     * - xrCreateSession
     * - xrCreateSwapchain
     */
    QUIRK_GLX_CONTEXT_IGNORED = 0,

    /**
     * This quirk indicates that the GLX context may be switched but not
     * restored by certain XR calls.
     * The affected calls are:
     * - xrCreateSwapchain
     */
    QUIRK_GLX_CONTEXT_CHANGED,

    /**
     * This quirk indicates that the GLX context may be unconditionally cleared
     * by various XR calls.
     * The affected calls are:
     * - xrCreateSwapchain
     * - xrAcquireSwapchainImage
     * - xrWaitSwapchainImage
     * - xrReleaseSwapchainImage
     * - xrEndFrame
     */
    QUIRK_GLX_CONTEXT_CLEARED,

    /**
     * This quirk verifies that OpenXR functions do not leave the GL context
     * current if it is cleared before the call.
     * This affects functions for which the OpenGL context must not be current
     * on another thread (as listed in the XR_KHR_opengl_enable specification at
     * https://registry.khronos.org/OpenXR/specs/1.1/html/xrspec.html#khr_opengl_enable-threading).
     *
     * This wraps other context related quirks, so you may wish to disable those
     * quirks when using this.
     */
    QUIRK_GL_CONTEXT_VERIFY_CLEAR,

    /**
     * This quirk verifies that OpenXR functions do not clear the GL context
     * if it is current before the call.
     * This affects functions for which the OpenGL context must not be current
     * on another thread (as listed in the XR_KHR_opengl_enable specification at
     * https://registry.khronos.org/OpenXR/specs/1.1/html/xrspec.html#khr_opengl_enable-threading).
     *
     * This quirk will not do anything if QUIRK_GL_CONTEXT_VERIFY_CLEAR is
     * enabled.
     */
    QUIRK_GL_CONTEXT_VERIFY_CURRENT,

    /**
     * This quirk verifies that OpenXR functions do not change whether the GL
     * context is current, without explicitly clearing or making current before
     * calls.
     * This affects functions for which the OpenGL context must not be current
     * on another thread (as listed in the XR_KHR_opengl_enable specification at
     * https://registry.khronos.org/OpenXR/specs/1.1/html/xrspec.html#khr_opengl_enable-threading).
     *
     * This wraps other context related quirks, so you may wish to disable those
     * quirks when using this.
     *
     * This quirk will not do anything if QUIRK_GL_CONTEXT_VERIFY_CLEAR or
     * QUIRK_GL_CONTEXT_VERIFY_CURRENT are enabled.
     */
    QUIRK_GL_CONTEXT_VERIFY_PASSIVE,

    /**
     * This quirk indicates that osgXR should avoid destroying the XR instance
     * to avoid hangs.
     */
    QUIRK_AVOID_DESTROY_INSTANCE,

    /**
     * This quirk indicates that swapchain subimage coordinates are treated with
     * the Y coordinates flipped (+Y down) and the top-left at the origin,
     * instead of the correct +Y up and bottom-left origin for OpenGL.
     */
    QUIRK_SUBIMAGE_FLIP_Y,

    /**
     * This quirk indicates that textures obtained from OpenXR should be
     * allocated with glTexImage before use so that apitrace replays work even
     * though it doesn't understand GL_EXT_memory_object functions.
     */
    QUIRK_APITRACE_TEXIMAGE,

    /**
     * This quirk indicates that the user presence changed events may contain a
     * null session, in which case the only running session should be assumed.
     */
    QUIRK_PRESENCE_SESSION_NULL,

    /**
     * This quirk indicates that osgXR should avoid recreating the session
     * without also recreating the instance.
     */
    QUIRK_AVOID_SESSION_RELOAD,

    /**
     * This quirk indicates that the GL_SRGB swapchain format should be avoided
     * due to breakage.
     */
    QUIRK_AVOID_SRGB8,

    QUIRK_MAX
} Quirk;

/**
 * Represents a set of OpenXR runtime quirks which require workarounds.
 */
class Quirks : public std::bitset<QUIRK_MAX>
{
    public:

        /**
         * Probe the OpenXR instance to see which quirks are required.
         */
        void probe(Instance *instance);
};

} // osgXR::OpenXR

} // osgXR

#endif
