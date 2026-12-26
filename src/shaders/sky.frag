#version 450
layout(location = 0) in vec3 vDir;
layout(location = 0) out vec4 color;
layout(set = 2, binding = 0) uniform samplerCube sky;

void main() { color = texture(sky, vDir); }