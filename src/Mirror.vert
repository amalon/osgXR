#version 140

out vec3 texcoord;

void main()
{
    // Discard gl_Vertex.z, which stores array index
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex.xyww;
    texcoord.st = gl_MultiTexCoord0.st;
    texcoord.p = gl_Vertex.z;
}
