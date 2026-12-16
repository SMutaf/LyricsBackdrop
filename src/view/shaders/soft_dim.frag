#version 440

// The dim behind the words: one colour, fading out towards all four edges
// over the same distance, so it has no edge anywhere -- not a box with its
// top and bottom softened and its sides cut off.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 colour;
    // How far in the fade reaches from each side, as a share of the width
    // and of the height.
    float featherX;
    float featherY;
};

void main() {
    vec2 t = qt_TexCoord0;
    float across = smoothstep(0.0, featherX, t.x) * smoothstep(0.0, featherX, 1.0 - t.x);
    float down = smoothstep(0.0, featherY, t.y) * smoothstep(0.0, featherY, 1.0 - t.y);
    float a = colour.a * across * down * qt_Opacity;
    fragColor = vec4(colour.rgb * a, a);
}
