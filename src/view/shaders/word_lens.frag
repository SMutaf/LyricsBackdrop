#version 440

// Words behind a lens: the middle of the picture is pulled taller, the more
// the nearer it is to where the glass is thickest, and the sides are left as
// they are.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // How much taller the middle is, and how far the glass reaches to either
    // side, as a share of the width.
    float power;
    float reach;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    float across = (qt_TexCoord0.x - 0.5) / max(reach, 0.001);
    float pull = 1.0 + power * max(0.0, 1.0 - across * across);
    float y = 0.5 + (qt_TexCoord0.y - 0.5) / pull;
    fragColor = texture(source, vec2(qt_TexCoord0.x, y)) * qt_Opacity;
}
