#version 440

layout(location = 0) in vec4 v_colour;
layout(location = 1) in vec2 v_corner;

layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    float radius;
    float band;

    float swell;
    float spread;
    float drift;

    float wander;
    float grain;

    vec2 centre;

    float gradient;
    float brightness;

    vec4 colour;
    vec4 colourTo;
};

void main() {
    // A soft disc rather than a square: a particle with corners reads as a
    // grain of sand, and this is meant to read as smoke.
    float away = length(v_corner);
    float lit = 1.0 - smoothstep(0.0, 1.0, away);

    // Squared, which takes the middle of it down as well and leaves nothing
    // but a glow.
    lit = lit * lit;

    float strength = lit * v_colour.a * qt_Opacity;

    // Added rather than laid over. The scene graph blends premultiplied
    // colour as source plus destination times one-less-the-source-alpha, so
    // an alpha of nothing leaves the destination whole and adds the colour
    // to it: which is what light does, and what lets thousands of faint
    // particles build up into smoke.
    fragColor = vec4(v_colour.rgb * strength, 0.0);
}
