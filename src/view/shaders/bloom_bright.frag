#version 440

// The bright part of the scene, which is all that blooms.
//
// Read from a small copy of everything drawn over the wallpaper, and only
// what is brighter than the threshold is kept: a soft knee rather than a
// cut, so that light just over the line does not switch on and off as it
// wavers about it. The colour is premultiplied, and so is what comes out.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // Where blooming starts, from nothing to one, and how wide the knee
    // above it is.
    float threshold;
    float knee;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    vec4 colour = texture(source, qt_TexCoord0);

    // How bright, by its brightest channel: a saturated red beam is as
    // bright as a white one to the eye that sees it burn.
    float bright = max(colour.r, max(colour.g, colour.b));

    float kept = smoothstep(threshold, threshold + max(knee, 0.001), bright);

    fragColor = vec4(colour.rgb * kept, 1.0) * qt_Opacity;
}
