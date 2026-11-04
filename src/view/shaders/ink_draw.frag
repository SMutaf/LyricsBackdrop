#version 440

// One mark of ink, laid on the paper.
//
// What it writes is how much ink is here, not a colour: the colour is the
// composite's business. One channel would do; four are written because that
// is the shape of the target, and the other three carry the same thing so
// that a blur over it has something to average.

layout(location = 0) in vec2 v_corner;
layout(location = 1) in float v_weight;

layout(location = 0) out vec4 fragColor;

void main() {
    float away = length(v_corner);
    if (away > 1.0) {
        discard;
    }

    // Soft, because a hard-edged mark laid down sixty times a second reads
    // as a trail of dots rather than as a stroke.
    float mark = 1.0 - smoothstep(0.0, 1.0, away);
    mark = mark * mark * v_weight;

    fragColor = vec4(mark, mark, mark, mark);
}
