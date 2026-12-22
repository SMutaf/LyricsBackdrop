#version 440

// The vinyl card's turntable, seen from straight above: a plain plinth in a
// breath of the wallpaper's colour, the platter with its ring of dots, and
// the record, whose grooves catch the lamp in two opposite fans. The label
// and the arm are drawn over it.
//
// None of this moves, so it is drawn once and kept. On a plate of 1120 by
// 540 units, from its middle, with y upwards.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    float radius;
    // The wallpaper's colour, and whether the plinth is a light or a dark
    // one, from nought to one.
    vec4 room;
    float bright;
    // The plinth's own colour, where one was chosen; clear where not.
    vec4 chosen;
};

const float kPi = 3.14159265;

float brightness(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
vec3 toLight(vec3 c) { return pow(max(c, 0.0), vec3(2.2)); }
vec3 vivid(vec3 c, float s) { return max(mix(vec3(brightness(c)), c, s), 0.0); }
float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float soft(float x) {
    float i = floor(x);
    float f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(hash(vec2(i, 3.0)), hash(vec2(i + 1.0, 3.0)), f);
}
float roundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

void main() {
    float unit = size.x / 1120.0;
    vec2 p = vec2(qt_TexCoord0.x - 0.5, 0.5 - qt_TexCoord0.y) * size / unit;
    vec2 b = size * 0.5 / unit;
    float px = 1.0 / unit;   // One pixel of the screen, in units.
    float r0 = radius / unit;

    float d = roundedBox(p, b, r0);
    vec2 e = vec2(0.5, 0.0);
    vec2 out_ = normalize(vec2(roundedBox(p + e, b, r0) - roundedBox(p - e, b, r0),
                               roundedBox(p + e.yx, b, r0) - roundedBox(p - e.yx, b, r0)) + vec2(1e-5));

    vec3 light = toLight(room.rgb);
    vec3 tone = light / max(brightness(light), 0.05);
    vec3 plinth = mix(mix(vec3(0.030), vivid(tone * 0.032, 0.8), 0.6),
                      mix(vec3(0.80), vivid(tone * 0.76, 0.30), 0.42), bright);
    plinth = mix(plinth, toLight(chosen.rgb), chosen.a);
    // A chosen colour may be dark or light; the light on its edges follows it.
    float pale = mix(bright, smoothstep(0.05, 0.4, brightness(plinth)), chosen.a);

    vec3 c = plinth * (1.04 + 0.13 * p.y / 270.0 - 0.05 * p.x / 560.0);
    c *= 1.0 + (hash(gl_FragCoord.xy) - 0.5) * 0.030;
    float lit = dot(out_, normalize(vec2(-0.45, 0.89)));
    c = mix(c, c * (1.0 + 0.55 * lit), smoothstep(-7.0, -1.0, d));
    c += vec3(smoothstep(-2.4 * px, -0.7 * px, d) * max(lit, 0.0) * mix(0.10, 0.20, pale));

    vec2 q = p - vec2(-282.0, 0.0);
    float r = length(q);
    float a = atan(q.y, q.x);
    float aa = 0.7 * px;

    c *= 1.0 - 0.50 * exp(-max(length(q - vec2(5.0, -12.0)) - 240.0, 0.0) / 15.0);

    // The platter, and round its edge the dots its speed is read by.
    vec3 metal = vec3(0.42) * (0.62 + 0.50 * pow(abs(cos(a * 2.0 + 0.7)), 3.0));
    metal = mix(metal, metal * vivid(tone, 0.5), 0.3);
    float along = (fract(a / (2.0 * kPi) * 150.0) - 0.5) * 2.0 * kPi * 238.5 / 150.0;
    metal = mix(metal, vec3(0.03), smoothstep(aa, -aa, length(vec2(along, r - 238.5)) - 2.1));
    c = mix(c, metal, smoothstep(aa, -aa, r - 243.0));

    // The record. Its grooves are finer than the screen on a small card, and
    // are let go to an even grey before they turn to rings that are not there.
    float seen = smoothstep(1.9, 0.9, px);
    float groove = mix(0.5, 0.5 + 0.5 * sin(r * 3.1), seen);
    float band = 0.72 + 0.28 * smoothstep(0.35, 0.65, soft(r * 0.23));
    float fan = pow(abs(cos(a - 2.05)), 16.0) + 0.45 * pow(abs(cos(a - 0.55)), 26.0);
    vec3 disc = vec3(0.010) + vec3(0.012) * groove * band;
    disc += mix(vec3(0.60, 0.66, 0.74), tone * 0.45, 0.45) * fan * (0.20 + 0.22 * groove * band)
            * smoothstep(96.0, 130.0, r);
    float wide = max(1.6, 1.3 * px);
    float gap = smoothstep(wide, 0.0, abs(r - 206.0)) + smoothstep(wide, 0.0, abs(r - 168.0))
                + smoothstep(wide, 0.0, abs(r - 131.0));
    disc = mix(disc, vec3(0.008) + vec3(0.06) * fan, min(gap, 1.0) * 0.8);
    disc += vec3(0.2) * fan * smoothstep(wide, 0.0, abs(r - 229.0));
    c = mix(c, disc, smoothstep(aa, -aa, r - 230.0));
    c = mix(c, vec3(0.012), smoothstep(aa, -aa, r - 92.0));

    vec3 colour = pow(max(c, 0.0), vec3(1.0 / 2.2)) + (hash(gl_FragCoord.xy + 19.0) - 0.5) / 255.0;
    fragColor = vec4(clamp(colour, 0.0, 1.0), 1.0) * qt_Opacity;
}
