#version 440
#extension GL_GOOGLE_include_directive : require

// Ribbed glass. What is far behind it is cut into strips; the line is brought up
// to it, and against the glass it can be read. Or its words are, one by one.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 ground;
    vec4 ink;
    vec4 glow;
    vec2 room;
    // The one patch of colour that wanders behind it all.
    vec2 patchAt;
    // How far off the line still is, and how much of it is there.
    float deep;
    float shown;
    vec4 told;
    vec4 late;
};

layout(binding = 1) uniform sampler2D words;

const float kRib = 48.0;
// How long a word takes to be against the glass.
const float kTakes = 0.5;

#include "sung.glsl"

// Through the glass, from where something that far off is seen: one of nine looks at it.
vec4 behind(vec2 p, float bend, float far, int i) {
    float j = (float(i) - 4.0) / 4.0;
    vec2 q = p + vec2(-bend * (far * 230.0 + 5.0) + j * far * 46.0, j * far * 20.0);
    return textureLod(words, q / room, far * 4.0);
}

// The word that is sung at one.x, and came one.y ago, while it is still being brought up.
float brought(vec2 one, vec2 p, float bend) {
    if (one.y >= kTakes) { return 0.0; }
    float far = pow(1.0 - one.y / kTakes, 3.0), sum = 0.0;
    for (int i = 0; i < 9; ++i) { sum += only(behind(p, bend, far, i), one.x); }
    return sum / 9.0 * clamp(one.y / 0.1, 0.0, 1.0);
}

void main() {
    vec2 p = qt_TexCoord0 * room;
    // Counted from the middle, so that the ribs are the same on both sides.
    float s = (fract((p.x - room.x * 0.5) / kRib) - 0.5) * 2.0;
    float bend = s * (0.35 + 0.65 * s * s);

    float word = 0.0;
    if (deep < 0.002) {
        // Up against the glass there is nothing to soften, and it stays there.
        vec4 at = texture(words, (p - vec2(bend * 5.0, 0.0)) / room);
        float coming = max(only(at, late.x) * step(late.y, kTakes), only(at, late.z) * step(late.w, kTakes));
        word = (at.a - coming) * step(0.0, since(at, told));
        word = max(word, max(brought(late.xy, p, bend), brought(late.zw, p, bend)));
    } else {
        for (int i = 0; i < 9; ++i) { word += behind(p, bend, deep, i).a; }
        word /= 9.0;
    }
    word *= shown;

    float r = length(vec2(p.x - bend * 190.0, p.y) - patchAt);
    vec3 colour = mix(ground.rgb, glow.rgb, (1.0 - smoothstep(180.0, 470.0, r)) * 0.92);
    colour = mix(colour, ink.rgb, word);
    // Each rib is lit on one side and dark on the other.
    colour *= 1.0 - 0.10 * smoothstep(0.55, 1.0, s);
    colour += 0.10 * (1.0 - smoothstep(-0.98, -0.72, s)) * (1.0 - word * 0.6);
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
