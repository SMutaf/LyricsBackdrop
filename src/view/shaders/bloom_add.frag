#version 440

// The bloom, added on top of the scene as light.
//
// What comes out has no alpha. The scene graph lays every colour on with
// the premultiplied rule -- this plus what is there times one less this
// alpha -- so a colour with an alpha of nothing is simply added: the
// bloom brightens what is under it and never covers it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    float intensity;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    vec3 bloom = texture(source, qt_TexCoord0).rgb * intensity;
    fragColor = vec4(bloom * qt_Opacity, 0.0);
}
