#version 440

// A picture printed in one ink, in one of three ways:
//
//   0  a photograph with only its light and dark left, and as much of a
//      grain, or of a copier's hard black and white, as is asked for
//   1  dots on a grid turned forty-five degrees, each as large as the
//      picture is dark where it sits, the way a newspaper prints one
//   2  cut lines that swell where the picture is dark, and a second set
//      across them in its shadows, the way a plate is engraved
//
// The tones are spread first, as a printer would set the levels: the
// picture's own darkest and lightest are taken as ink and paper, or a cover
// that is nearly all shadow would print as a solid block.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // The print's size in pixels, and how many of them are one unit.
    vec2 size;
    float unit;
    float kind;
    // From one dot or line to the next, in units.
    float pitch;
    // How the light is spread before it is printed: how hard, and round what.
    float hard;
    float middle;
    // For the photograph: its grain, in steps of 128, and how far it is
    // pushed to plain black and white; nought is not at all.
    float grain;
    float push;
    // How round its corners are, in pixels.
    float round_;
    // Torn out rather than cut: how far its edges wander, in units.
    float torn;
    vec4 ink;
    vec4 paper;
};

layout(binding = 1) uniform sampler2D source;

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float soft(float x, float row) {
    float i = floor(x);
    float f = fract(x);
    return mix(hash(vec2(i, row)), hash(vec2(i + 1.0, row)), f * f * (3.0 - 2.0 * f));
}
float lightness(vec2 uv) {
    vec4 picture = texture(source, clamp(uv, vec2(0.0), vec2(1.0)));
    return dot(picture.a > 0.001 ? picture.rgb / picture.a : vec3(1.0), vec3(0.299, 0.587, 0.114));
}

void main() {
    float lo = 1.0;
    float hi = 0.0;
    for (int i = 0; i < 9; ++i) {
        for (int j = 0; j < 9; ++j) {
            float l = lightness((vec2(float(i), float(j)) + 0.5) / 9.0);
            lo = min(lo, l);
            hi = max(hi, l);
        }
    }
    float span = max(hi - lo, 0.10);
    vec2 at = qt_TexCoord0 * size;
    // A dot or a line no finer than the screen can show.
    float step_ = max(pitch * unit, 2.6);

    float on;
    if (kind < 0.5) {
        float v = (lightness(qt_TexCoord0) - lo) / span;
        v = clamp((v - middle) * hard + middle, 0.0, 1.0);
        v += (hash(floor(at) + 3.0) - 0.5) * grain / 128.0;
        if (push > 0.0) {
            v = (v - 0.5) * push + 0.5;
        }
        on = 1.0 - clamp(v, 0.0, 1.0);
    } else if (kind < 1.5) {
        const float c = 0.70710678;
        mat2 turn = mat2(c, -c, c, c);
        vec2 turned = turn * at;
        vec2 home = (floor(turned / step_) + 0.5) * step_;
        on = 0.0;
        // A dot may grow past its own cell, so its neighbours are looked at.
        for (int y = -1; y <= 1; ++y) {
            for (int x = -1; x <= 1; ++x) {
                vec2 mid = home + vec2(float(x), float(y)) * step_;
                float v = (lightness(transpose(turn) * mid / size) - lo) / span;
                v = clamp((v - middle) * hard + middle, 0.0, 1.0);
                float r = step_ * sqrt((1.0 - v) / 3.14159) * 1.14;
                on = max(on, step(0.18, r) * (1.0 - smoothstep(r - 0.55, r + 0.55, length(turned - mid))));
            }
        }
    } else {
        float v = (lightness(qt_TexCoord0) - lo) / span;
        float k = 1.0 - clamp((v - middle) * hard + middle, 0.0, 1.0);
        float bend = 6.0 * unit * sin(qt_TexCoord0.x * 6.2832 * 1.3 + at.y / unit * 0.012);
        float a = abs(fract((at.y - bend) / step_) - 0.5) * step_;
        float first = step_ * max(0.10, k * 0.86) * 0.5;
        on = 1.0 - smoothstep(first - 0.5, first + 0.5, a);
        float slant = (at.y - (at.x - size.x * 0.5) * 0.62) * 0.85;
        float b = abs(fract(slant / step_) - 0.5) * step_;
        float second = step_ * max(0.0, k - 0.62) * 1.2 * 0.5;
        on = max(on, step(0.01, second) * (1.0 - smoothstep(second - 0.5, second + 0.5, b)));
    }

    vec2 q = abs(at - size * 0.5) - size * 0.5 + vec2(round_);
    float inside = round_ > 0.0 ? clamp(0.5 - (length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - round_), 0.0, 1.0) : 1.0;
    if (torn > 0.0) {
        vec4 far = vec4(at, size - at) / unit;
        vec4 bite = torn * vec4(soft(at.y / unit / 34.0, 1.0) * 0.88 + soft(at.y / unit / 5.0, 5.0) * 0.12,
                                soft(at.x / unit / 38.0, 2.0) * 0.88 + soft(at.x / unit / 5.0, 6.0) * 0.12,
                                soft(at.y / unit / 31.0, 3.0) * 0.88 + soft(at.y / unit / 5.0, 7.0) * 0.12,
                                soft(at.x / unit / 36.0, 4.0) * 0.88 + soft(at.x / unit / 5.0, 8.0) * 0.12);
        vec4 left = (far - bite) * unit;
        inside *= clamp(min(min(left.x, left.y), min(left.z, left.w)) + 0.5, 0.0, 1.0);
        // The paper's own white where it tore.
        on *= smoothstep(0.0, 1.0, min(min(left.x, left.y), min(left.z, left.w)) / unit);
    }
    fragColor = mix(paper, ink, clamp(on, 0.0, 1.0)) * inside * qt_Opacity;
}
