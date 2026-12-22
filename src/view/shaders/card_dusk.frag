#version 440

// An evening screen-printed on a festival's poster: the sky running down
// through four inks, a sun in it with thin rings round it, and three rows of
// hills in front. Drawn in two parts, the sky and the hills, so that
// something can be put between them.
//
// On a poster of 660 by 920 units.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float hills;
    float px;
    // Whether there is a sun in it, or something in its place.
    float sun;
    vec4 s0;
    vec4 s1;
    vec4 s2;
    vec4 s3;
    vec4 u0;
    vec4 u1;
    vec4 u2;
    vec4 h0;
    vec4 h1;
    vec4 h2;
    vec4 h3;
};

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

void hill(inout vec4 c, vec2 p, float y, float a, float f, float turn, vec3 top, vec3 foot) {
    float x = p.x / 660.0 * 6.2832 * f;
    float line = y + sin(x + turn) * a + sin(x * 2.1 + turn * 1.7) * a * 0.28;
    float on = smoothstep(-px, px, p.y - line);
    c = mix(c, vec4(mix(top, foot, clamp((p.y - y + a) / (190.0 + a), 0.0, 1.0)), 1.0), on);
}

void main() {
    vec2 p = qt_TexCoord0 * vec2(660.0, 920.0);
    vec4 c;
    if (hills < 0.5) {
        float t = qt_TexCoord0.y;
        vec3 sky = t < 0.42 ? mix(s0.rgb, s1.rgb, t / 0.42)
                   : t < 0.62 ? mix(s1.rgb, s2.rgb, (t - 0.42) / 0.20)
                              : mix(s2.rgb, s3.rgb, clamp((t - 0.62) / 0.16, 0.0, 1.0));
        vec2 q = p - vec2(330.0, 812.0);
        float r = length(q);
        float down = clamp((q.y + 176.0) / 281.6, 0.0, 1.0);
        vec3 disc = down < 0.6 ? mix(u0.rgb, u1.rgb, down / 0.6) : mix(u1.rgb, u2.rgb, (down - 0.6) / 0.4);
        for (int i = 1; i <= 5; ++i) {
            float k = float(i);
            float ring = 176.0 + k * 17.0 + k * k * 1.6;
            float wide = (2.2 - 0.3 * k) * 0.5;
            sky = mix(sky, u1.rgb, sun * (0.42 - 0.07 * k) * (1.0 - smoothstep(wide - px * 0.5, wide + px * 0.7, abs(r - ring))));
        }
        c = vec4(mix(sky, disc, sun * (1.0 - smoothstep(176.0 - px, 176.0 + px, r))), 1.0);
    } else {
        c = vec4(0.0, 0.0, 0.0, 0.0);
        hill(c, p, 806.0, 18.0, 0.8, 0.4, h0.rgb, mix(h0.rgb, h1.rgb, 0.75));
        hill(c, p, 838.0, 15.0, 0.95, 2.6, h1.rgb, h2.rgb);
        hill(c, p, 872.0, 9.0, 0.8, 4.6, h2.rgb, h3.rgb);
    }
    float n = hash(gl_FragCoord.xy) - 0.5;
    // Already as light as it is there: see what mixing it did.
    c.rgb += c.a * n * 26.0 / 255.0 * (hash(gl_FragCoord.xy + 71.0) > 0.35 ? 0.55 : 1.0);
    c.rgb = clamp(c.rgb, vec3(0.0), vec3(c.a));
    fragColor = c * qt_Opacity;
}
