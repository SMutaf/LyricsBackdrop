#version 440

// The cyberpunk card's plate: near black, two of its corners cut away, with a
// neon edge running from cyan at its foot to magenta at its head, scanlines,
// and a six-sided frame that fills as the song goes. Drawn twice: once
// larger than the card, under it, for the light the edge throws on the
// wallpaper, and once as the card's face.
//
// On a plate of 1180 by 660 units.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // How far this reaches past the plate, in units, a pixel in units, and
    // how much of the song has gone.
    float room;
    float px;
    float along;
    float strength;
    vec4 low;
    vec4 high;
};

const vec2 kHalf = vec2(590.0, 330.0);
const float kCut = 68.0;

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
// How far outside the plate, its top right and bottom left corners cut.
float plate(vec2 p) {
    vec2 q = abs(p) - kHalf;
    float box = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0);
    float a = dot(p - vec2(kHalf.x - kCut, -kHalf.y), vec2(0.70710678, -0.70710678));
    float b = dot(p - vec2(-kHalf.x + kCut, kHalf.y), vec2(-0.70710678, 0.70710678));
    return max(box, max(a, b));
}
float hex(vec2 p, float r) {
    const vec3 k = vec3(-0.8660254, 0.5, 0.57735);
    vec2 q = abs(p.yx);
    q -= 2.0 * min(dot(k.xy, q), 0.0) * k.xy;
    float inside = r * 0.8660254;
    q -= vec2(clamp(q.x, -k.z * inside, k.z * inside), inside);
    return length(q) * sign(q.y);
}
float line(float d, float wide) { return 1.0 - smoothstep(wide * 0.5 - px * 0.5, wide * 0.5 + px * 0.6, abs(d)); }

void main() {
    vec2 whole = 2.0 * (kHalf + vec2(room));
    vec2 p = (qt_TexCoord0 - 0.5) * whole;
    float d = plate(p);
    float t = clamp((dot(p, normalize(vec2(1180.0, -660.0))) / 1352.0) + 0.5, 0.0, 1.0);
    vec3 violet = vec3(0.54, 0.42, 1.0);
    vec3 neon = t < 0.5 ? mix(low.rgb, violet, smoothstep(0.08, 0.5, t)) : mix(violet, high.rgb, smoothstep(0.5, 0.92, t));

    if (room > 0.0) {
        float a = strength * exp(-pow(max(d, 0.0) / 24.0, 1.15));
        vec2 far = (whole * 0.5 - abs(p)) / room;
        a *= smoothstep(0.0, 0.5, min(far.x, far.y));
        fragColor = vec4(neon * a, a * 0.8) * qt_Opacity;
        return;
    }

    vec2 u = p + kHalf;
    vec3 c = mix(vec3(0.026, 0.046, 0.092), vec3(0.050, 0.026, 0.104), clamp((u.x + u.y) / 1840.0, 0.0, 1.0));
    c += high.rgb * 0.17 * max(0.0, 1.0 - length((u - vec2(1180.0, 0.0)) / vec2(708.0, 462.0)));
    c += low.rgb * 0.13 * max(0.0, 1.0 - length((u - vec2(0.0, 660.0)) / vec2(708.0, 528.0)));
    if (mod(u.y, 4.0) < 1.0) c += vec3(0.47, 0.78, 1.0) * 0.030;

    // The edge, its light on the glass, and the two marks inside it.
    c += neon * 0.55 * exp(d / 13.0) + neon * 0.10 * exp(d / 46.0);
    c = mix(c, neon, line(d + 1.6, 3.4));
    c = mix(c, vec3(1.0), 0.65 * line(d + 1.4, 1.0));
    float inner = plate(p) + 14.0;
    float head = step(1082.0, u.x) * step(u.y, 98.0);
    float foot = step(u.x, 98.0) * step(562.0, u.y);
    c = mix(c, high.rgb, head * line(inner, 3.0));
    c = mix(c, low.rgb, foot * line(inner, 3.0));

    // The frame round the cover, from its top round to where the song is.
    vec2 q = u - vec2(214.0, 246.0);
    float h = hex(q, 156.0);
    float turn = fract(atan(q.x, -q.y) / 6.2831853 + 1.0);
    c += high.rgb * 0.75 * exp(-abs(h) / 7.0) * step(0.0, h + 14.0);
    c = mix(c, vec3(0.231, 0.165, 0.361), line(h, 5.0));
    c = mix(c, neon * 1.05, line(h, 5.0) * step(turn, along));

    c += (hash(gl_FragCoord.xy) - 0.5) / 255.0;
    fragColor = vec4(clamp(c, 0.0, 1.0), 1.0) * qt_Opacity;
}
