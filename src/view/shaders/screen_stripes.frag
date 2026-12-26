#version 440
#extension GL_GOOGLE_include_directive : require

// A sheet of straight lines. Inside the letters they are thicker and half a step
// off, and that is all there is to read the words by.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 ground;
    vec4 ink;
    vec2 room;
    float grain;
    // How far across the line has come, and how much of it has gone.
    float come;
    float gone;
    vec4 told;
};

layout(binding = 1) uniform sampler2D words;

const float kPitch = 13.5;

#include "sung.glsl"

void main() {
    vec2 at = qt_TexCoord0 * room;
    float shown = smoothstep(0.0, 1.0, (come * (room.x + 780.0) - at.x) / 700.0) * (1.0 - gone);

    // Every stroke reads the letters at its own height, so that it goes across
    // unbroken however it bends.
    float cover = 0.0;
    for (int i = -1; i < 2; ++i) {
        float y = (floor(at.y / kPitch) + float(i) + 0.5) * kPitch;
        float w = sung(texture(words, vec2(qt_TexCoord0.x, y / room.y)), told, 0.34) * shown;
        float thick = mix(0.85, 5.1, w), off = at.y - y + w * kPitch * 0.5;
        cover = max(cover, clamp((min(off + grain * 0.5, thick) - max(off - grain * 0.5, -thick)) / grain, 0.0, 1.0));
    }
    fragColor = vec4(mix(ground.rgb, ink.rgb, cover), 1.0) * qt_Opacity;
}
