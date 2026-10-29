#version 440

// One piece of a bar, as a quad that covers the piece and the light around
// it.
//
// The quad carries where it is inside the row rather than a colour per
// corner: the piece's shape, its rounded top, the way it fades towards the
// floor and the glow around it are all worked out for each pixel in the
// fragment shader, which is what makes a rounded top a curve rather than a
// few steps and the glow a falloff rather than a second, wider rectangle.

layout(location = 0) in vec2 position;

// The colour this bar is drawn in, already carrying its place along the row.
layout(location = 1) in vec4 colour;

// Where this corner is, in the row's own pixels: x across from the middle of
// the bar, y up from the floor of the row.
layout(location = 2) in vec2 inside;

// The piece: half its width, where it starts and ends up the row, and how
// round its corners are. A negative corner rounds both ends rather than only
// the top, which is what makes a dot a dot.
layout(location = 3) in vec4 shape;

// How tall the bar is standing, which is what the fade is measured against.
// Negative where this quad is the reflection under the row.
layout(location = 4) in float fade;

layout(location = 0) out vec4 v_colour;
layout(location = 1) out vec2 v_inside;
layout(location = 2) out vec4 v_shape;
layout(location = 3) out float v_fade;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float glow;
    float glowMargin;
    float fadeAtTheFloor;
};

void main() {
    v_colour = colour;
    v_inside = inside;
    v_shape = shape;
    v_fade = fade;

    gl_Position = qt_Matrix * vec4(position, 0.0, 1.0);
}
