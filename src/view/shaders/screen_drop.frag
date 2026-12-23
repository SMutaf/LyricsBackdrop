#version 440

// The soft shadow a sheet or a disc throws on what is behind it: the shape out of
// focus, worked out rather than blurred, so it is one draw at any size.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 tone;
    // Of the shape, and of the room round it that this is drawn over.
    vec2 shape;
    vec2 room;
    // How far out of focus.
    float soft;
    float disc;
};

// How much of a sheet's shade is left at x, from its middle.
vec2 across(vec2 x, vec2 halves) {
    vec2 a = (x + halves) / soft;
    vec2 b = (x - halves) / soft;
    // Near enough to the integral of a bell.
    return 0.5 * (tanh(a * 1.2) - tanh(b * 1.2));
}

void main() {
    vec2 at = (qt_TexCoord0 - 0.5) * room;
    vec2 sheet = across(at, shape * 0.5);
    float round = 0.5 - 0.5 * tanh((length(at) - shape.x * 0.5) / soft * 1.2);
    float dark = mix(sheet.x * sheet.y, round, disc) * tone.a * qt_Opacity;
    fragColor = vec4(tone.rgb * dark, dark);
}
