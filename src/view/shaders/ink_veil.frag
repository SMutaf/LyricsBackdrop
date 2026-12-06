#version 440

// The veils, laid on the paper.
//
// The sheet holds how much ink has gathered at each place, which can go
// well past one where many strands have crossed. Ink does not get brighter
// than black, so it is laid down the way ink is: each further layer
// darkens what is left.

layout(location = 0) in vec2 v_at;
layout(location = 0) out vec4 fragColor;

layout(binding = 1) uniform sampler2D sheet;

layout(std140, binding = 0) uniform buf {
    vec4 ink;

    float flip;

    // Whether the ink is added to what is behind it or laid over it.
    float added;

    // How much of the veils shows at all, and how quickly layers of them
    // build to the full colour.
    float strength;
    float gain;
};

void main() {
    vec2 me = vec2(v_at.x, flip > 0.5 ? 1.0 - v_at.y : v_at.y);

    float gathered = max(texture(sheet, me).r, 0.0);

    // The veils never build past about half, however many layers of them
    // there are: they are what the strands leave behind, and the strands
    // have to stay brighter than it. Left to build to the full colour, the
    // middle of a busy passage went solid and the strands in it were lost.
    const float kCap = 0.5;
    float alpha = kCap * (1.0 - exp(-gathered * gain / kCap)) * strength;

    if (alpha <= 0.002) {
        discard;
    }

    fragColor = vec4(ink.rgb * alpha, (added > 0.5) ? 0.0 : alpha);
}
