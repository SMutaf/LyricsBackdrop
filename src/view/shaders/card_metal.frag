#version 440

// Brushed metal: long scratches all one way, and the light rolling over it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    float unit;
    float depth;
    vec4 base;
};

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float streak(vec2 at, float cells, float fine) {
    float y = floor(at.y / fine);
    float x = at.x * cells + hash(vec2(y, cells)) * 9.0;
    float i = floor(x);
    float f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(hash(vec2(i, y + cells * 13.0)), hash(vec2(i + 1.0, y + cells * 13.0)), f) - 0.5;
}

void main() {
    vec2 at = vec2(qt_TexCoord0.x, qt_TexCoord0.y * size.y);
    float s = 0.9 * streak(at, 3.0, 1.0) + 0.65 * streak(at, 9.0, 1.0) + 0.5 * streak(at, 34.0, 1.0);
    vec3 c = base.rgb + s * depth / 255.0;
    float y = qt_TexCoord0.y;
    float light = 0.30 * (1.0 - smoothstep(0.0, 0.24, y)) - 0.11 * smoothstep(0.20, 0.46, y) * (1.0 - smoothstep(0.46, 0.62, y))
                  + 0.15 * smoothstep(0.46, 0.62, y) * (1.0 - smoothstep(0.62, 0.86, y)) - 0.20 * smoothstep(0.66, 1.0, y);
    c = light > 0.0 ? mix(c, vec3(1.0), light) : mix(c, vec3(0.08, 0.10, 0.16), -light);
    fragColor = vec4(clamp(c, 0.0, 1.0), 1.0) * qt_Opacity;
}
