#version 140

#pragma import_defines (OSGXR_SWAPCHAIN_LAYERED)
in vec3 texcoord;
#ifdef OSGXR_SWAPCHAIN_LAYERED
    uniform sampler2DArray tex;
    #define TEXCOORD texcoord
#else
    uniform sampler2D tex;
    #define TEXCOORD texcoord.st
#endif

void main()
{
    gl_FragColor = texture(tex, TEXCOORD);
}
