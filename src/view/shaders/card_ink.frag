#version 440

// Ink on paper: what is set comes out with edges that are not quite even and
// a speck missing here and there, where the paper did not take it. Pressed
// hard, as type is in a letterpress, it leaves a light edge under each letter
// and a dark one over it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // The size in pixels, and how many of them are one unit of the card's.
    vec2 size;
    float unit;
    // How far the edges wander, in units; how much is missing, one the usual;
    // and how hard it was pressed, from nought to one.
    float spread;
    float wear;
    float press;
};

layout(binding = 1) uniform sampler2D source;

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float soft(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

vec4 set(vec2 at) {
    // Never finer than the screen, or it is only noise.
    vec2 p = at / max(unit, 0.8);
    vec2 off = vec2(soft(p * 0.9 + 4.0), soft(p * 0.9 + 57.0)) - 0.5;
    vec4 c = texture(source, (at + off * spread * unit) / size);
    float m = 0.58 * soft(p * 0.5 + 9.0) + 0.27 * soft(p * 1.1 + 21.0) + 0.15 * soft(p * 2.2 + 40.0);
    return c * clamp(1.0 - (m - 0.74) * 9.0 * wear, 0.0, 1.0);
}

void main() {
    vec2 at = qt_TexCoord0 * size;
    vec4 c = set(at);
    if (press > 0.0) {
        float light = set(at - vec2(0.0, 1.2 * unit)).a * 0.85 * press;
        float dark = set(at + vec2(0.0, 0.9 * unit)).a * 0.32 * press;
        c += vec4(light) * (1.0 - c.a);
        c += vec4(vec3(0.24, 0.16, 0.04) * dark, dark) * (1.0 - c.a);
    }
    fragColor = c * qt_Opacity;
}
