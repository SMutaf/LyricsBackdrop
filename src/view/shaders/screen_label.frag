#version 440
#extension GL_GOOGLE_include_directive : require

// A strip of plastic tape with letters pressed into it from behind: raised, and
// lighter where the plastic has been stretched. Each is as it comes.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 plastic;
    vec4 pressed;
    // The strip, with the margin round it that its edges are drawn in, and where
    // in the picture of the letters it begins.
    vec2 shape;
    vec2 from;
    vec2 room;
    float margin;
    float grain;
    vec4 told;
};

layout(binding = 1) uniform sampler2D words;
layout(binding = 2) uniform sampler2D soft;

#include "sung.glsl"

float highAt(vec2 at) { return sung(texture(soft, at), told, 0.09); }

void main() {
    vec2 p = qt_TexCoord0 * (shape + 2.0 * margin) - margin;
    vec2 q = abs(p - shape * 0.5) - shape * 0.5 + 5.0;
    float edge = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - 5.0;
    float cover = clamp(0.5 - edge / grain, 0.0, 1.0);

    float v = clamp(p.y / shape.y, 0.0, 1.0);
    vec3 colour = plastic.rgb;
    // Shiny: a bright upper edge, a sheen that stops halfway and a dark foot.
    colour = mix(colour, vec3(1.0), v < 0.07 ? mix(0.30, 0.05, v / 0.07) : (v < 0.5 ? 0.06 : 0.06 * (1.0 - smoothstep(0.5, 0.56, v))));
    colour *= 1.0 - (v < 0.93 ? 0.05 * smoothstep(0.56, 0.93, v) : mix(0.05, 0.32, (v - 0.93) / 0.07));

    vec2 at = (from + p) / room, one = 1.6 / room;
    float high = highAt(at);
    vec2 slope = vec2(highAt(at + vec2(one.x, 0.0)) - highAt(at - vec2(one.x, 0.0)),
                      highAt(at + vec2(0.0, one.y)) - highAt(at - vec2(0.0, one.y)));
    float light = dot(slope, vec2(0.45, 0.9));
    colour = mix(colour, pressed.rgb, high * 0.42);
    colour = mix(colour, pressed.rgb, sung(texture(words, at), told, 0.09));
    colour += light * 0.55;
    fragColor = vec4(clamp(colour, 0.0, 1.0), 1.0) * cover * qt_Opacity;
}
