#version 440

// The glass cards: a slab of calm, frosted glass lying on the desktop.
//
// What is behind is seen through it: blurred and quietened in the middle,
// where the words are, and clear and bent at the rim, the way the rounded
// edge of a thick pane bends it, its three colours a hair apart. The rim
// catches a light from above on the left, and a little of it again on the far
// side. There is no frame and no shine across the face: the glass is made of
// the wallpaper, and only its edge says it is there.
//
// White words have to read on any wallpaper, so however bright it is, the
// glass never lets more than so much light through under them.
//
// Two shapes: a rounded box, and two drops run into one another -- a round
// one and a pill, joined by a neck as liquid is.
//
// Worked out in light rather than in the screen's colours. Everything is in
// pixels, from the middle of the card, with y upwards.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // The card's size and its corners' radius.
    vec2 size;
    float radius;

    // How far the picture of what is behind reaches past the card.
    float margin;

    // How deep the rounded edge is, and how soft the frost.
    float bevel;
    float frost;

    // The glass' own colour, how much of it, and how much more of it where
    // the words are, from this far across.
    vec4 tintColour;
    float tintAmount;
    float tintUnderWords;
    float wordsFrom;

    // The cover set into it: its middle, half its side and its corners'
    // radius; the colour it lights the glass round it with, and how much.
    vec4 coverBox;
    vec4 coverColour;
    float coverGlow;

    // The two drops: the round one's middle, across, and its radius; where
    // the pill starts, and half its height. No radius, and it is a box.
    vec4 drops;
    // How round the neck between them is.
    float neck;
};

layout(binding = 1) uniform sampler2D backdrop;

const float kGolden = 2.39996323;

float roundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

// The round drop, the pill, and the neck: a circle outside both that
// touches each, so that the outline runs from one into the other without a
// corner anywhere.
float dropsAt(vec2 p) {
    float r1 = drops.y;
    float r2 = drops.w;
    float right = size.x * 0.5;
    float d = min(length(p - vec2(drops.x, 0.0)) - r1,
                  roundedBox(p - vec2((drops.z + right) * 0.5, 0.0), vec2((right - drops.z) * 0.5, r2), r2));

    float between = drops.z + r2 - drops.x;
    float a = r1 + neck;
    float b = r2 + neck;
    float fx = (between * between + a * a - b * b) / (2.0 * between);
    float fy = sqrt(max(a * a - fx * fx, 0.0));
    vec2 q = vec2(p.x - drops.x, abs(p.y));
    bool within = fx * q.y - fy * q.x < 0.0 && (fx - between) * q.y - fy * (q.x - between) > 0.0;
    return within ? neck - length(q - vec2(fx, fy)) : d;
}

float shapeAt(vec2 p) {
    return drops.y > 0.0 ? dropsAt(p)
                         : roundedBox(p, size * 0.5, min(radius, min(size.x, size.y) * 0.5));
}

vec3 toLight(vec3 c) { return pow(max(c, 0.0), vec3(2.2)); }
float brightness(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

vec3 behind(vec2 p, float level) {
    vec2 full = size + vec2(2.0 * margin);
    vec2 uv = (vec2(p.x, -p.y) + full * 0.5) / full;
    return textureLod(backdrop, clamp(uv, vec2(0.001), vec2(0.999)), level).rgb;
}

// A soft blur, gathered along a golden-angle spiral from copies about as
// soft as the gap between one tap and the next.
vec3 frosted(vec2 p) {
    float level = max(log2(max(frost, 1.0) * 0.8) - 0.5, 0.0);
    vec3 sum = vec3(0.0);
    float total = 0.0;
    for (int i = 0; i < 24; ++i) {
        float f = float(i) + 0.5;
        float r = sqrt(f / 24.0) * 2.4 * frost;
        float w = exp(-0.5 * r * r / (frost * frost));
        sum += behind(p + r * vec2(cos(f * kGolden), sin(f * kGolden)), level) * w;
        total += w;
    }
    return toLight(sum / total);
}

void main() {
    vec2 p = vec2(qt_TexCoord0.x - 0.5, 0.5 - qt_TexCoord0.y) * size;
    float d = shapeAt(p);
    float aa = max(fwidth(d), 1e-3);
    // The card cuts it to its outline, softly; this only leaves out what is
    // clear of that, or the edge would be softened twice and show the shadow.
    float inside = 1.0 - smoothstep(aa, 2.0 * aa, d);
    if (inside <= 0.0) {
        fragColor = vec4(0.0);
        return;
    }

    vec2 e = vec2(0.5, 0.0);
    vec2 out_ = normalize(vec2(shapeAt(p + e) - shapeAt(p - e), shapeAt(p + e.yx) - shapeAt(p - e.yx)) + vec2(1e-5));

    // How far up the rounded edge this is, and how steep it is there.
    float edge = clamp(1.0 + d / bevel, 0.0, 1.0);
    float steep = edge * edge * edge;
    vec2 bent = -out_ * steep * bevel * 1.35;

    vec3 glass = frosted(p + bent);
    float clear = smoothstep(0.45, 1.0, edge) * 0.75;
    if (clear > 0.0) {
        vec3 sharp = toLight(vec3(behind(p + bent * 1.035, 0.0).r,
                                  behind(p + bent, 0.0).g,
                                  behind(p + bent * 0.965, 0.0).b));
        glass = mix(glass, sharp, clear);
    }
    glass = max(mix(vec3(brightness(glass)), glass, 1.22), 0.0);

    float underWords = smoothstep(wordsFrom - bevel, wordsFrom + bevel, p.x);
    float amount = (tintAmount + tintUnderWords * underWords) * (1.0 - 0.35 * steep);
    glass = mix(glass, toLight(tintColour.rgb), amount);

    // No brighter than white words read on.
    float bright = brightness(glass);
    float held = 0.17 * (1.0 - exp(-bright / 0.17));
    glass *= mix(1.0, held / max(bright, 1e-4), 1.0 - steep);

    // The cover's light in the glass, and the shade it throws on it.
    if (coverBox.z > 0.0) {
        float c = roundedBox(p - coverBox.xy, vec2(coverBox.z), coverBox.w);
        glass += toLight(coverColour.rgb) * coverGlow * exp(-max(c, 0.0) / (size.y * 0.26));
        float below = roundedBox(p - coverBox.xy + vec2(0.0, size.y * 0.022), vec2(coverBox.z * 0.97), coverBox.w);
        glass *= 1.0 - 0.34 * exp(-max(below, 0.0) / (size.y * 0.035));
    }

    // Light on the rim: a hairline, brightest where it faces the light.
    float facing = dot(out_, normalize(vec2(-0.55, 0.83)));
    float lit = max(facing, 0.0);
    float away = max(-facing, 0.0);
    float rim = smoothstep(-2.6, -0.9, d);
    glass += vec3(rim * (0.13 + pow(lit, 1.5) + 0.55 * pow(away, 2.2)));
    glass += vec3(steep * (0.16 * lit * lit + 0.05 * away * away));
    glass *= 1.0 - 0.10 * smoothstep(0.55, 0.95, edge) * (1.0 - smoothstep(0.95, 1.0, edge));

    vec3 colour = pow(max(glass, 0.0), vec3(1.0 / 2.2)) + (hash(p + 7.0) - 0.5) / 160.0;
    fragColor = vec4(clamp(colour, 0.0, 1.0), 1.0) * inside * qt_Opacity;
}
