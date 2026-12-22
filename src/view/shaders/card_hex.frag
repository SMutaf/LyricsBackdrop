#version 440

// The cover cut to six sides, standing on a point, with a thin dark line where
// it meets the card.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    float unit;
};

layout(binding = 1) uniform sampler2D source;

float hex(vec2 p, float r) {
    const vec3 k = vec3(-0.8660254, 0.5, 0.57735);
    vec2 q = abs(p.yx);
    q -= 2.0 * min(dot(k.xy, q), 0.0) * k.xy;
    float inside = r * 0.8660254;
    q -= vec2(clamp(q.x, -k.z * inside, k.z * inside), inside);
    return length(q) * sign(q.y);
}

void main() {
    vec2 p = (qt_TexCoord0 - 0.5) * size;
    float d = hex(p, size.y * 0.5 - 1.0);
    vec4 c = texture(source, qt_TexCoord0);
    c.rgb *= mix(1.0, 0.5, smoothstep(-2.4 * unit, -0.6 * unit, d));
    fragColor = c * (1.0 - smoothstep(-0.5, 0.7, d)) * qt_Opacity;
}
