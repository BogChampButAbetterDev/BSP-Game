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

    if (vLight > 1.5)  
    {
        color = vec4(vTint.rgb, t.a);
    }
    else
    {
        float band = 0.35;
        if (vLight > 0.75) band = 1.0;
        else if (vLight > 0.35) band = 0.65;

        color = vec4(t.rgb * band, t.a);
    }
}
