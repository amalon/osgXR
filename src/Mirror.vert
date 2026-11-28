#version 140

out vec3 texcoord;

uniform vec4 posRect;
uniform vec4 texRect;

void main()
{
    // Transform gl_Vertex to screen coordinates
    // Discard gl_Vertex.z, which stores array index
    vec4 pos = vec4(posRect.xy + gl_Vertex.xy * posRect.zw, 0, 1);
    gl_Position = gl_ModelViewProjectionMatrix * pos;
    // Transform texture coordinate out of view rect
    texcoord.st = texRect.xy + gl_MultiTexCoord0.st * texRect.zw;
    texcoord.p = gl_Vertex.z;
}
