#version 440

// Five colours from the cover, each with a place of its own on the card and
// running softly into the ones beside it. They are given lightest first and
// laid from the top right corner to the bottom left, so that a colour always
// lies next to its nearest and no two mix to mud.
//
// Under the words the field is held no brighter than white words read on,
// whatever the cover; only the corner above them is let shine.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 c0;
    vec4 c1;
    vec4 c2;
    vec4 c3;
    vec4 c4;
    // How far round the colours have drifted, in turns of the circle, and
    // how much the bass swells them.
    float drift;
    float swell;
    // Whether to hold the field down under the words, and the film's grain.
    float held;
    float grain;
};

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float soft(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
vec3 toLight(vec3 c) { return pow(max(c, 0.0), vec3(2.2)); }

float at(vec2 v, vec2 place, float reach, float turn) {
    vec2 moved = place + 0.055 * vec2(sin(drift + turn), cos(drift + turn * 1.7));
    float d = length(v - moved) / (reach * (1.0 + 0.10 * swell));
    return exp(-d * d);
}

void main() {
    vec2 u = vec2(qt_TexCoord0.x, 1.0 - qt_TexCoord0.y);
    vec2 v = u + (vec2(soft(u * 2.1 + 4.0), soft(u * 2.1 + 9.0)) - 0.5) * 0.34;

    float w0 = at(v, vec2(1.06, 1.06), 0.40, 0.0);
    float w1 = at(v, vec2(0.76, 1.02), 0.31, 1.3) + at(v, vec2(1.10, 0.66), 0.24, 2.1);
    float w2 = at(v, vec2(0.30, 0.66), 0.44, 3.0) + 0.8 * at(v, vec2(0.90, 0.30), 0.32, 4.2);
    float w3 = at(v, vec2(0.02, 0.98), 0.34, 5.1) + at(v, vec2(0.20, 0.02), 0.46, 0.7);
    float w4 = 0.7 * at(v, vec2(0.66, -0.02), 0.36, 2.7);
    vec3 c = (toLight(c0.rgb) * w0 + toLight(c1.rgb) * w1 + toLight(c2.rgb) * w2
              + toLight(c4.rgb) * w3 + toLight(c3.rgb) * w4) / (w0 + w1 + w2 + w3 + w4 + 1e-4);

    c *= mix(0.80, 1.0, smoothstep(0.0, 1.0, u.y));

    float bright = dot(c, vec3(0.2126, 0.7152, 0.0722));
    float corner = smoothstep(0.55, 1.0, u.x) * smoothstep(0.62, 0.95, u.y);
    float most = mix(0.19, 0.75, corner);
    float kept = most * (1.0 - exp(-bright / most));
    c *= mix(1.0, kept / max(bright, 1e-4), held);

    vec3 colour = pow(c, vec3(1.0 / 2.2)) + (hash(gl_FragCoord.xy) - 0.5) * (1.0 / 255.0 + grain * 0.045);
    fragColor = vec4(clamp(colour, 0.0, 1.0), 1.0) * qt_Opacity;
}
