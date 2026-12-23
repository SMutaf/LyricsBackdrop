#version 440

// The light of a copier going down the glass: above it is the new page, below it
// still the old one.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 room;
    float bar;
};

layout(binding = 1) uniform sampler2D now;
layout(binding = 2) uniform sampler2D was;

void main() {
    float y = qt_TexCoord0.y * room.y, light = bar * (room.y + 160.0) - 80.0, near = (y - light) / 26.0;
    vec3 colour = y < light ? texture(now, qt_TexCoord0).rgb : texture(was, qt_TexCoord0).rgb;
    colour = mix(colour, vec3(1.0), exp(-near * near) * step(bar, 0.999));
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
