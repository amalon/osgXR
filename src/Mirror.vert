#version 140

out vec3 texcoord;

uniform vec4 posRect;

void main()
{
    // Transform gl_Vertex to screen coordinates
    // Discard gl_Vertex.z, which stores array index
    vec4 pos = vec4(posRect.xy + gl_Vertex.xy * posRect.zw, 0, 1);
    gl_Position = gl_ModelViewProjectionMatrix * pos;
    texcoord.st = gl_MultiTexCoord0.st;
    texcoord.p = gl_Vertex.z;
}
