#version 440
#extension GL_GOOGLE_include_directive : require

// The line lies on the bottom of a pool. A drop falls for each one, and its ring
// takes the last line away as it widens and leaves the next. Where the words come one by
// one a small one falls on each.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 room;
    // Where the drop fell, how far its ring has got and how strong it still is.
    vec2 drop;
    float grain;
    float front;
    float force;
    float time;
    vec4 told;
    // The drops on the two words that came last: where, and how long ago.
    vec3 one;
    vec3 two;
};

layout(binding = 1) uniform sampler2D now;
layout(binding = 2) uniform sampler2D was;

#include "sung.glsl"

// How far the ring of a small drop pushes what is under it, and how bright it is there.
vec3 ringOf(vec3 tap, vec2 p) {
    vec2 d = p - tap.xy;
    float r = length(d), front = 30.0 + 520.0 * tap.z, behind = (r - front) / 62.0;
    float ring = exp(-behind * behind) * exp(-3.4 * tap.z);
    return vec3(d / max(r, 1.0) * cos((r - front) / 17.0) * ring * 26.0, ring * 0.16 * cos((r - front) / 17.0 + 1.1));
}

void main() {
    vec2 p = qt_TexCoord0 * room, d = p - drop;
    float r = length(d), behind = (r - front) / 150.0;
    float ring = exp(-behind * behind) * force;
    vec2 push = d / max(r, 1.0) * cos((r - front) / 26.0) * ring * 34.0;

    vec3 small = ringOf(one, p) + ringOf(two, p);
    push += small.xy;

    float s = time * 0.55;
    push += vec2(sin(p.y / 92.0 + s * 2.1) + sin((p.x + p.y) / 143.0 - s * 1.7),
                 cos(p.x / 105.0 + s * 1.6) + sin((p.x - p.y) / 128.0 + s * 2.3)) * 1.9;
    vec2 q = p + push;
    float word = mix(texture(was, q / room).a, sung(texture(now, q / room), told, 0.24), smoothstep(-20.0, 20.0, front - r));

    vec2 seam = abs(fract((q - room * 0.5) / 135.0 + 0.5) - 0.5) * 135.0;
    float grout = 1.0 - smoothstep(1.6, 1.6 + grain * 1.5, min(seam.x, seam.y));
    // The net of light the surface throws on the bottom.
    vec2 k = q / 190.0;
    float net = 0.0;
    for (int i = 0; i < 3; ++i) {
        k += vec2(sin(k.y * 1.7 + s + float(i) * 2.0), cos(k.x * 1.5 - s * 0.8 + float(i))) * 0.55;
        float line = 1.0 - abs(sin(k.x * 1.3 + k.y)), square = line * line;
        net += square * square * square * line;
    }

    vec3 colour = mix(vec3(0.55, 0.87, 0.87), vec3(0.36, 0.74, 0.80), qt_TexCoord0.y);
    colour = mix(colour, vec3(0.72, 0.94, 0.93), grout * 0.34) + net * 0.038;
    colour = mix(colour, vec3(0.02, 0.24, 0.36) + net * 0.02, word);
    colour += ring * 0.20 * cos((r - front) / 26.0 + 1.1) + small.z;
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
