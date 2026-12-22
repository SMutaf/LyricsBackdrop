#version 440

// A sheet of paper: slow clouds in the pulp, single fibres lying in it, a
// grain as fine as the screen, and the edges a little darker where the light
// and the air have been at it. A sheet that has been through a copier has
// its specks of toner as well.
//
// Everything is worked out from where a point is on the sheet, in the card's
// own units, so a sheet looks the same at every size, and the seed makes one
// sheet different from the next.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // The sheet's size in pixels, and how many of them are one unit.
    vec2 size;
    float unit;
    float seed;
    vec4 base;
    vec4 edgeColour;
    // How strong each part is: the clouds and the grain in steps of 255, how
    // many cells in a hundred hold a fibre or a speck, and the edge's share.
    float clouds;
    float grain;
    float fibres;
    float specks;
    float edge;
};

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

void main() {
    vec2 at = qt_TexCoord0 * size / unit;
    vec2 all = size / unit;
    vec2 own = at + vec2(seed * 37.0, seed * 91.0);
    vec3 c = base.rgb;

    float cell = all.x / 6.0;
    float cloud = (soft(own / cell) - 0.62) + 0.5 * (soft(own / cell * 2.8 + 7.0) - 0.5)
                  + 0.32 * (soft(own / cell * 11.0 + 3.0) - 0.5);
    c += vec3(1.0, 0.98, 0.90) * cloud * clouds * 1.7 / 255.0;

    // Fibres: at most one to a cell of sixteen units, each a hair with a
    // bend in it, dark or light.
    float px = 1.0 / unit;
    if (fibres > 0.0) {
        vec2 home = floor(own / 16.0);
        for (int y = -1; y <= 1; ++y) {
            for (int x = -1; x <= 1; ++x) {
                vec2 k = home + vec2(float(x), float(y));
                if (hash(k + 0.7) * 100.0 > fibres) continue;
                vec2 middle = (k + vec2(hash(k + 11.3), hash(k + 5.1))) * 16.0;
                float turn = hash(k + 2.9) * 6.2832;
                vec2 along = vec2(cos(turn), sin(turn));
                float half_ = 2.0 + hash(k + 8.8) * 6.0;
                vec2 q = own - middle;
                float s = dot(q, along);
                float t = dot(q, vec2(-along.y, along.x)) + (hash(k + 4.4) - 0.5) * 3.0 * (s * s / (half_ * half_) - 0.5);
                float thick = 0.20 + hash(k + 6.6) * 0.20;
                float wide = max(thick, 0.45 * px);
                float on = (1.0 - smoothstep(wide * 0.5, wide * 0.5 + 0.8 * px, abs(t))) * (thick / wide)
                           * (1.0 - smoothstep(half_ - 1.0, half_, abs(s)));
                bool dark = hash(k + 9.9) > 0.5;
                float deep = dark ? 0.06 + hash(k + 1.2) * 0.16 : 0.14 + hash(k + 1.2) * 0.32;
                c = mix(c, dark ? vec3(0.35, 0.27, 0.16) : vec3(1.0), on * deep);
            }
        }
    }

    if (specks > 0.0) {
        vec2 k = floor(own / 18.0);
        if (hash(k + 31.7) * 100.0 < specks) {
            float r = 0.22 + pow(hash(k + 3.3), 2.5) * 1.15;
            vec2 middle = (k + 0.15 + 0.7 * vec2(hash(k + 1.9), hash(k + 7.7))) * 18.0;
            float on = 1.0 - smoothstep(r - 0.4 * px, r + 0.6 * px, length(own - middle));
            c = mix(c, vec3(0.06), on * (0.12 + 0.6 * hash(k + 12.1)));
        }
    }

    if (edge > 0.0) {
        float deep = min(all.x, all.y) * 0.10;
        vec4 far = vec4(at, all - at) / deep;
        for (int i = 0; i < 4; ++i) {
            c = mix(c, edgeColour.rgb, edge * clamp(1.0 - far[i], 0.0, 1.0));
        }
    }

    c += (hash(gl_FragCoord.xy + seed) - 0.5) * 2.0 * grain / 255.0;
    fragColor = vec4(clamp(c, 0.0, 1.0), 1.0) * qt_Opacity;
}
