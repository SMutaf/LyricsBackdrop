#version 440

// A picture fading away towards its two sides.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // Where it begins and where it is all there, as shares of the width in
    // from either side.
    float from;
    float to;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    float side = min(qt_TexCoord0.x, 1.0 - qt_TexCoord0.x);
    fragColor = texture(source, qt_TexCoord0) * smoothstep(from, to, side) * qt_Opacity;
}
