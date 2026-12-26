#version 440
#extension GL_GOOGLE_include_directive : require

// The words of a line as they come, in one colour.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 ink;
    vec4 told;
};

layout(binding = 1) uniform sampler2D words;

#include "sung.glsl"

void main() {
    fragColor = vec4(ink.rgb, 1.0) * sung(texture(words, qt_TexCoord0), told, 0.12) * qt_Opacity;
}
