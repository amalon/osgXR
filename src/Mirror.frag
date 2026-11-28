#version 140

#pragma import_defines (OSGXR_SWAPCHAIN_LAYERED)
in vec3 texcoord;
#ifdef OSGXR_SWAPCHAIN_LAYERED
    uniform sampler2DArray tex;
    #define TEXCOORD(COORD) (COORD)
#else
    uniform sampler2D tex;
    #define TEXCOORD(COORD) (COORD).st
#endif

uniform vec4 texRect;

void main()
{
    vec2 halfTexelSize = vec2(0.5) / textureSize(tex, 0).xy;
    vec2 minCoord = texRect.xy + halfTexelSize;
    vec2 maxCoord = texRect.xy + texRect.zw - halfTexelSize;
    vec3 texcoordClamped = vec3(clamp(texcoord.xy, minCoord, maxCoord),
                                texcoord.z);
    gl_FragColor = texture(tex, TEXCOORD(texcoordClamped));
}
