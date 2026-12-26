#version 450
layout(location = 0) out vec3 vDir;
layout(set = 1, binding = 0) uniform Sky { vec4 right; vec4 up; vec4 fwd; };

void main()
{
    vec2 p = vec2(gl_VertexIndex == 1 ? 3.0 : -1.0, gl_VertexIndex == 2 ? 3.0 : -1.0);
    vDir = fwd.xyz + right.xyz * p.x + up.xyz * p.y;
    gl_Position = vec4(p, 1.0, 1.0);   // depth 1.0 = farthest
}