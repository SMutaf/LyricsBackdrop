#version 440

// One string, as a ribbon wide enough to hold the light around it.
//
// Without a shader a lit string is two ribbons — the line, and a wider
// fainter one behind it standing in for the glow. Here it is one ribbon that
// carries how far across it each pixel is, and the falloff is worked out per
// pixel, so the light around a string is a curve rather than a second edge.

layout(location = 0) in vec2 position;

// The colour this part of the string is drawn in. It changes along the
// string when the set is a gradient, which is why it is a vertex at all.
layout(location = 1) in vec4 colour;

// How far across the ribbon this corner is, in pixels, measured from the
// middle of the string; how thick the string itself is there; and how much
// light this string is carrying, which is its own because a string that is
// swinging harder is lit brighter.
layout(location = 2) in vec3 across;

layout(location = 0) out vec4 v_colour;
layout(location = 1) out vec3 v_across;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float glowWidth;
};

void main() {
    v_colour = colour;
    v_across = across;

    gl_Position = qt_Matrix * vec4(position, 0.0, 1.0);
}
