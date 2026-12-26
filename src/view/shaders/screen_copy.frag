#version 440
#extension GL_GOOGLE_include_directive : require

// The light of a copier going down the glass: above it is the new page, below it
// still the old one. Where the words come one by one the page is still empty then, and
// each of them is burnt into it from above.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 paper;
    vec4 toner;
    vec2 room;
    float bar;
    vec4 told;
};

layout(binding = 1) uniform sampler2D now;
layout(binding = 2) uniform sampler2D was;

#include "sung.glsl"

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

void main() {
    float y = qt_TexCoord0.y * room.y, light = bar * (room.y + 160.0) - 80.0, near = (y - light) / 26.0;
    vec3 next = texture(now, qt_TexCoord0).rgb;
    float ago = since(vec4(1.0, next.g, 0.0, 1.0), told) / 0.16;
    // In grains, the fewer the less of it has come.
    float burnt = mix(next.b, next.r, step(hash(floor(qt_TexCoord0 * room / 3.0)) * 0.98 + 0.01, ago));
    vec3 colour = mix(paper.rgb, toner.rgb, y < light ? burnt : texture(was, qt_TexCoord0).r);
    colour = mix(colour, vec3(1.0), exp(-near * near) * step(bar, 0.999));
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
