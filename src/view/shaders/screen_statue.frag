#version 440

// The statue in her colours. What is behind her does not show through her leaves: where one
// of them hangs free there is the colour of the room behind it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec3 low;
    vec3 high;
    vec3 ground;
};

layout(binding = 1) uniform sampler2D her;

void main() {
    vec4 leaf = texture(her, qt_TexCoord0);
    float there = min(1.0, 1.25 * leaf.a);
    vec3 colour = low * leaf.a + (high - low) * leaf.r + ground * 0.985 * (there - leaf.a);
    fragColor = vec4(colour, there) * qt_Opacity;
}
