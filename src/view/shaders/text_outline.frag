#version 440

// Only the edge of the words: a line drawn just outside each letter and
// nothing inside it, so the letters are hollow and the wallpaper shows
// through them.
//
// The mask is the words, filled; the edge is wherever something round a
// point is covered and the point itself is not.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 colour;
    // One pixel of the mask, as a share of its width and height.
    vec2 texel;
    // How thick the edge is, in pixels.
    float widthPx;
};

layout(binding = 1) uniform sampler2D mask;

void main() {
    float own = texture(mask, qt_TexCoord0).a;
    float around = 0.0;
    for (int i = 0; i < 12; ++i) {
        float angle = 6.2831853 * float(i) / 12.0;
        vec2 offset = vec2(cos(angle), sin(angle)) * texel * widthPx;
        around = max(around, texture(mask, qt_TexCoord0 + offset).a);
    }

    float edge = clamp(around - own, 0.0, 1.0);
    float a = edge * colour.a * qt_Opacity;
    fragColor = vec4(colour.rgb * a, a);
}
