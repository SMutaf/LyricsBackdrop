#version 440
#extension GL_GOOGLE_include_directive : require

// The long shadow letters throw on a wall: from every point, back towards the
// sun until a letter is in the way. The nearer it is the darker the shadow. A word that
// is only just coming does not reach as far yet.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // How far the longest shadow reaches, as a share of the picture.
    vec2 way;
    vec4 close;
    vec4 away;
    vec4 told;
};

layout(binding = 1) uniform sampler2D words;

const int kSteps = 44;

#include "sung.glsl"

void main() {
    vec3 colour = vec3(0.0);
    float cover = 0.0;
    for (int i = 1; i <= kSteps; ++i) {
        float d = float(i) / float(kSteps);
        vec4 at = texture(words, qt_TexCoord0 - way * d);
        float ago = since(at, told), reach = 1.0 - pow(1.0 - clamp(ago / 0.5, 0.0, 1.0), 3.0);
        float a = at.a * step(0.0, ago) * smoothstep(d - 0.04, d, reach) * (1.0 - cover);
        colour += mix(close.rgb, away.rgb, pow(d, 0.9)) * a;
        cover += a;
        if (cover > 0.985) {
            break;
        }
    }
    fragColor = vec4(colour, cover) * qt_Opacity;
}
