#version 440

// One reel of a cassette through its window: the tape wound on it, brown,
// ring upon ring with the light fanned over it, and the hub in the middle
// with its teeth. The hub turns; the light on the tape does not.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // Pixels across, how many of them are one unit, how far out the tape
    // reaches in units, and how far the hub has turned.
    vec2 size;
    float unit;
    float pack;
    float turn;
};

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

vec4 over(vec4 under, vec3 c, float a) { return vec4(mix(under.rgb, c, a), max(under.a, a)); }

void main() {
    vec2 p = (qt_TexCoord0 - 0.5) * size / unit;
    float r = length(p);
    float a = atan(p.y, p.x);
    float aa = 0.7 / unit;

    vec4 c = vec4(0.0);
    float on = 1.0 - smoothstep(pack - aa, pack + aa, r);
    float t = clamp((r - 40.0) / max(1.0, pack - 40.0), 0.0, 1.0);
    vec3 tape = t < 0.7 ? mix(vec3(0.165, 0.090, 0.070), vec3(0.290, 0.173, 0.125), t / 0.7)
                        : mix(vec3(0.290, 0.173, 0.125), vec3(0.427, 0.275, 0.204), (t - 0.7) / 0.3);
    float ring = hash(vec2(floor(r / 1.15), 5.0));
    float seen = smoothstep(0.5, 0.9, unit);
    tape = mix(tape, ring > 0.5 ? vec3(1.0, 0.80, 0.67) : vec3(0.0), seen * (0.02 + 0.13 * hash(vec2(floor(r / 1.15), 8.0))));
    float fan = pow(max(0.0, cos(2.0 * (a - 1.2))), 2.0);
    tape = mix(tape, vec3(1.0, 0.86, 0.76), 0.28 * fan);
    c = over(c, tape, on);
    // The hub's shade on the tape, its face, its rim, and its teeth.
    c.rgb *= 1.0 - 0.55 * on * (1.0 - smoothstep(50.0, 66.0, length(p - vec2(0.0, 4.0))));
    float face = 1.0 - smoothstep(53.0 - aa, 53.0 + aa, r);
    c = over(c, mix(vec3(1.0), vec3(0.79, 0.75, 0.74), clamp((p.x + p.y) / 140.0 + 0.5, 0.0, 1.0)), face);
    c = over(c, vec3(0.47, 0.39, 0.41), 0.5 * (1.0 - smoothstep(0.4, 0.6 + aa, abs(r - 45.0))));
    float tooth = abs(fract((a - turn) / 6.2832 * 6.0) - 0.5) * 2.0;
    float hole = mix(33.0, 22.0, smoothstep(0.62, 0.78, tooth));
    c = over(c, vec3(0.110, 0.059, 0.086), 1.0 - smoothstep(hole - aa, hole + aa, r));

    fragColor = vec4(c.rgb * c.a, c.a) * qt_Opacity;
}
