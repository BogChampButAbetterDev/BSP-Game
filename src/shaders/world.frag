#version 450
layout(location = 0) in vec2 vUV;
layout(location = 1) in float vLight;
layout(location = 2) in vec4 vTint;
layout(location = 0) out vec4 color;
layout(set = 2, binding = 0) uniform sampler2D tex;

void main()
{
    vec4 t = texture(tex, vUV) * vTint;
    if (t.a == 0.0) discard;
    color = vec4(t.rgb * vLight, 1.0);
}
