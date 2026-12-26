#version 440

// A fanzine page off a worn-out copier: the paper was moved while the light went
// by, so the letters slip in two places, and the toner runs out down the page.
// Worked out once for each page, as how much toner there is on it:
//   red    with its words      blue   without them, which is only dirt
//   green  when the word that is there comes, as the words themselves say it

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 room;
    // What this page was drawn from: the same page is always worn the same way.
    float seed;
};

layout(binding = 1) uniform sampler2D words;

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

float cloud(vec2 p) {
    float sum = 0.0, k = 0.5;
    for (int i = 0; i < 5; ++i) {
        sum += k * noise(p);
        p = mat2(1.6, 1.2, -1.2, 1.6) * p + 7.3;
        k *= 0.5;
    }
    return sum;
}

void main() {
    vec2 p = qt_TexCoord0 * room;
    float v = qt_TexCoord0.y;

    // Two slips, a long one and a short one.
    float y0 = 0.18 + 0.5 * hash(vec2(seed, 1.0)), h0 = 0.10 + 0.08 * hash(vec2(seed, 2.0));
    float k0 = clamp((v - y0) / h0, 0.0, 1.0), way = hash(vec2(seed, 3.0)) > 0.5 ? 1.0 : -1.0;
    // Never as far as the words are from the edge of the paper.
    float x = way * 74.0 * k0 * k0 * step(v, y0 + h0);
    float y1 = fract(y0 + 0.42), k1 = clamp((v - y1) / 0.035, 0.0, 1.0);
    x -= way * 44.0 * k1 * step(v, y1 + 0.035);
    x += (noise(vec2(p.y / 2.2, seed)) - 0.5) * 5.0;

    vec4 at = texture(words, vec2(p.x + x, p.y) / room);
    float word = at.a;
    float ink = smoothstep(0.4, 0.6, word + (noise(p / 2.4 + seed) - 0.5) * 0.35);

    // Out of toner: a screen of dots that opens up.
    vec2 g = mat2(0.8, 0.6, -0.6, 0.8) * p / 11.0;
    float open = 0.50 * smoothstep(0.45, 1.15, cloud(p / 260.0 + seed * 3.0) + 0.55 * v);
    ink *= smoothstep(open - 0.06, open + 0.06, length(fract(g) - 0.5) + 0.001);

    float dirt = smoothstep(0.70, 0.73, cloud(p / 4.0 + seed * 9.0)) * 0.55
                 + smoothstep(0.985, 1.0, hash(vec2(floor(p.x / 3.0), seed))) * 0.16;
    fragColor = vec4(clamp(max(ink, dirt * (1.0 - word)), 0.0, 1.0), at.g / max(at.r, 0.002), clamp(dirt, 0.0, 1.0), 1.0) * qt_Opacity;
}
