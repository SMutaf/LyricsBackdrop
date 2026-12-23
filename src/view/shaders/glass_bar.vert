#version 440

// One bar of the spectrum's glass look, or the light a few of them throw on
// the wall behind them: a quad that covers it and the soft edge round it.
// What it looks like is worked out for each pixel in the fragment shader.

layout(location = 0) in vec2 position;

// The colour of this part of the row.
layout(location = 1) in vec4 colour;

// Where this corner is, in the pixels of a screen 1080 tall: across from the
// middle of the bar, and up from the floor of the row.
layout(location = 2) in vec2 inside;

// The bar: half its width, how tall it stands, how loud its part of the song
// is and how far along the row it is. Light instead of glass has a width
// below nothing: how much of the row it stands for.
layout(location = 3) in vec4 bar;

layout(location = 0) out vec4 v_colour;
layout(location = 1) out vec2 v_inside;
layout(location = 2) out vec4 v_bar;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float kick;
    float since;
    float hat;
    float seconds;
    float heard;
    float glow;
    float wall;
    float tallest;
    float perPixel;
};

void main() {
    v_colour = colour;
    v_inside = inside;
    v_bar = bar;

    gl_Position = qt_Matrix * vec4(position, 0.0, 1.0);
}
