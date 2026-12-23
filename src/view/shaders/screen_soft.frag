#version 440

// One way of a blur in two: across, then down. Run on as few pixels as the
// softness needs, so that the same few taps do for any of it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // One pixel of the copy along the way it is run.
    vec2 way;
    // How soft, in those pixels.
    float by;
};

layout(binding = 1) uniform sampler2D source;

const int kReach = 12;

void main() {
    vec4 sum = vec4(0.0);
    float all = 0.0;
    for (int i = -kReach; i <= kReach; ++i) {
        float d = float(i), w = exp(-d * d / (2.0 * by * by));
        sum += texture(source, qt_TexCoord0 + way * d) * w;
        all += w;
    }
    fragColor = sum / all * qt_Opacity;
}
