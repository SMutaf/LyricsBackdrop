#version 440

// The edge of a card that is solid: a hairline of light just inside its
// outline, brightest where it faces the light, above on the left.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    float radius;
    // All the way round, and as much again where it faces the light.
    float base;
    float facing;
};

float roundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

void main() {
    vec2 p = vec2(qt_TexCoord0.x - 0.5, 0.5 - qt_TexCoord0.y) * size;
    vec2 b = size * 0.5;
    float d = roundedBox(p, b, radius);
    vec2 e = vec2(0.5, 0.0);
    vec2 out_ = normalize(vec2(roundedBox(p + e, b, radius) - roundedBox(p - e, b, radius),
                               roundedBox(p + e.yx, b, radius) - roundedBox(p - e.yx, b, radius)) + vec2(1e-5));
    float lit = dot(out_, normalize(vec2(-0.45, 0.89)));
    float a = smoothstep(-2.4, -0.7, d) * smoothstep(0.7, -0.3, d) * (base + facing * max(lit, 0.0) + facing * 0.25 * max(-lit, 0.0));
    fragColor = vec4(clamp(a, 0.0, 1.0) * qt_Opacity);
}
