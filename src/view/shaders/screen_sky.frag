#version 440
#extension GL_GOOGLE_include_directive : require

// A line written in vapour on an empty sky. It loosens while it stands, and when
// its time is over the wind takes it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 high;
    vec4 low;
    vec4 ink;
    vec2 room;
    float time;
    // How far across the new line is written, how long it has stood, and how far
    // each of the two has blown away.
    float come;
    float old;
    float gone;
    float wasGone;
    vec4 told;
};

layout(binding = 1) uniform sampler2D now;
layout(binding = 2) uniform sampler2D nowWide;
layout(binding = 3) uniform sampler2D was;
layout(binding = 4) uniform sampler2D wasWide;
// Two clouds on a tile.
layout(binding = 5) uniform sampler2D clouds;

const float kCells = 16.0;

#include "sung.glsl"

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

// Where in the picture of the words to look, for the wind having moved them.
vec2 blown(vec2 p, vec2 drift, float age, float away) {
    vec2 at = (p - drift) / 90.0 / kCells;
    vec2 torn = texture(clouds, at).rg - 0.47;
    // The same without its small parts, which only bends the letters.
    vec2 bent = textureLod(clouds, at * 0.7, 4.0).rg - 0.48;
    vec2 w = mix(bent * 1.3, torn, 0.25 + 0.75 * away);
    return p + w * (16.0 + 14.0 * age + 340.0 * away * away) - vec2(150.0 * away * away, 0.0);
}

float fineAt(vec2 p, vec2 drift) { return texture(clouds, (p - drift * 1.4) / 34.0 / kCells + 0.31).g - 0.47; }

float vapour(float close, float far, float fine, float age, float away) {
    float d = mix(close, far, 0.30 + 0.28 * age + 0.4 * away) + fine * (0.62 + 0.2 * away) * smoothstep(0.02, 0.35, far);
    return smoothstep(0.10, 0.82, d) * pow(max(0.0, 1.0 - away), 1.6);
}

void main() {
    vec2 p = qt_TexCoord0 * room, drift = vec2(time * 9.0, 0.0);

    vec2 q = blown(p, drift, old, gone);
    float written = smoothstep(0.0, 1.0, (come * (room.x + 580.0) - p.x + (texture(clouds, p / 60.0 / kCells).r - 0.48) * 260.0) / 420.0);
    // Or a word at a time, each gathering out of the air as it comes.
    vec4 far = texture(nowWide, q / room);
    written *= smoothstep(0.0, 1.0, (since(far, told) / 0.5 + (texture(clouds, p / 60.0 / kCells + 0.17).r - 0.48) * 0.9) / 0.9);
    float d = vapour(texture(now, q / room).a, far.a, fineAt(q, drift), old, gone) * written;
    if (wasGone < 1.0) {
        q = blown(p, drift, 0.5, wasGone);
        d = max(d, vapour(texture(was, q / room).a, texture(wasWide, q / room).a,
                          fineAt(q, drift), 0.5, wasGone));
    }

    vec3 sky = mix(high.rgb, low.rgb, pow(qt_TexCoord0.y, 0.85));
    vec3 colour = mix(sky, ink.rgb - 0.06 * (1.0 - d), d * 0.97);
    fragColor = vec4(colour + (hash(p) - 0.5) / 200.0, 1.0) * qt_Opacity;
}
