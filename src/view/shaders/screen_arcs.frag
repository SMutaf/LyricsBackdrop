#version 440

// Six rings round one middle, each a piece of a circle with square ends. Their
// edges are worked out rather than drawn, so they are smooth at any size.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 ground;
    vec4 ink;
    vec4 loud;
    vec2 room;
    vec2 middle;
    float grain;
    // Of each: where round the circle its middle is, and how long it is.
    vec2 ring0;
    vec2 ring1;
    vec2 ring2;
    vec2 ring3;
    vec2 ring4;
    vec2 ring5;
};

const float kTau = 6.28318530718;

float arc(vec2 at, float radius, float thick, vec2 ring) {
    float far = length(at);
    float side = abs(far - radius) - thick * 0.5;
    float turn = atan(at.y, at.x) - ring.x;
    turn = abs(turn - kTau * floor(turn / kTau + 0.5));
    // How far past its end, measured along the ring.
    float end = (turn - min(ring.y, kTau) * 0.5) * far;
    return clamp(0.5 - max(side, end) / grain, 0.0, 1.0);
}

void main() {
    vec2 at = qt_TexCoord0 * room - middle;

    float dark = arc(at, 92.0, 70.0, ring0);
    dark = max(dark, arc(at, 186.0, 44.0, ring1));
    dark = max(dark, arc(at, 356.0, 26.0, ring3));
    dark = max(dark, arc(at, 470.0, 128.0, ring4));
    dark = max(dark, arc(at, 632.0, 18.0, ring5));

    vec3 colour = mix(ground.rgb, ink.rgb, dark);
    colour = mix(colour, loud.rgb, arc(at, 268.0, 92.0, ring2));
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
