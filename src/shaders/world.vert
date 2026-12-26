#version 450 
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inUV;
layout(location = 2) in float inLight;
layout(location = 0) out vec2 vUV;
layout(location = 1) out float vLight;
layout(set = 1, binding = 0) uniform Camera { mat4 viewProj; };

void main()
{
    vUV = inUV;
    vLight = inLight;
    gl_Position = viewProj * vec4(inPos, 1.0);
}
