#version 440

// Two clouds that have nothing to do with each other, in red and in green, on a
// tile that goes on at its edges: for a screen to look up rather than work out.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
};

const float kCells = 16.0;

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

float noise(vec2 p, float cells, float seed) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    vec2 a = mod(i, cells) + seed, b = mod(i + 1.0, cells) + seed;
    return mix(mix(hash(a), hash(vec2(b.x, a.y)), f.x), mix(hash(vec2(a.x, b.y)), hash(b), f.x), f.y);
}

float cloud(vec2 p, float seed) {
    float sum = 0.0, k = 0.5, cells = kCells;
    for (int i = 0; i < 5; ++i) {
        // Each finer one is moved over a little, so that their edges do not meet.
        sum += k * noise(p * cells / kCells + float(i) * 0.37, cells, seed + float(i) * 41.0);
        cells *= 2.0;
        k *= 0.5;
    }
    return sum;
}

void main() {
    vec2 p = qt_TexCoord0 * kCells;
    fragColor = vec4(cloud(p, 3.0), cloud(p, 311.0), 0.0, 1.0);
}
