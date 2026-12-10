#version 440

// One way of a blur in two: across, then down, each nine taps of a
// gaussian. Run on a small copy, so a few taps reach far.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // One tap's step, in texture coordinates: along x for the pass
    // across, along y for the pass down.
    vec2 step;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    // A gaussian of nine taps, its weights adding up to one.
    const float weights[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

    vec3 sum = texture(source, qt_TexCoord0).rgb * weights[0];
    for (int tap = 1; tap < 5; ++tap) {
        vec2 offset = step * float(tap);
        sum += texture(source, qt_TexCoord0 + offset).rgb * weights[tap];
        sum += texture(source, qt_TexCoord0 - offset).rgb * weights[tap];
    }

    fragColor = vec4(sum, 1.0) * qt_Opacity;
}
