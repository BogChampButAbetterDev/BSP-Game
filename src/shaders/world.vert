#version 450 
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inColor;
layout(location = 0) out vec3 vColor;
layout(set = 1, binding = 0) uniform Camera { mat4 viewProj; };

void main()
{
    vColor = inColor;
    gl_Position = viewProj * vec4(inPos, 1.0);
}
