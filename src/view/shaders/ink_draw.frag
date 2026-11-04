#version 440

// One stroke of ink, laid on the sheet.
//
// What it writes is how much ink is here, not a colour: the colour is the
// last pass's business, which is what lets the same simulation be dark
// strands or glowing ones.

layout(location = 0) in vec2 v_along;
layout(location = 1) in float v_length;
layout(location = 2) in float v_weight;

layout(location = 0) out vec4 fragColor;

void main() {
    // How far this pixel is from the line running from nothing to the
    // stroke's length, with both ends rounded off. That rounding is what
    // joins one frame's stroke to the next: they share an end, and two
    // round ends on the same spot are one continuous line.
    float u = v_along.x;
    float w = v_along.y;

    float away = length(vec2(u - clamp(u, 0.0, v_length), w));

    if (away > 1.0) {
        discard;
    }

    float mark = 1.0 - smoothstep(0.0, 1.0, away);
    mark = mark * mark * v_weight;

    fragColor = vec4(mark, mark, mark, mark);
}
