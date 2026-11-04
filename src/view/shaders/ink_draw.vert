#version 440

// One filament, as a small quad placed where the simulation says it is.
//
// The vertex carries nothing but which filament it belongs to and which
// corner of its quad it is. Where it goes is read out of the state texture,
// which is why the processor never touches a position.

layout(location = 0) in vec2 corner;
layout(location = 1) in float index;

layout(location = 0) out vec2 v_corner;
layout(location = 1) out float v_weight;

layout(binding = 1) uniform sampler2D isAt;

layout(std140, binding = 0) uniform buf {
    // How big one mark is, in the paper's own units, and how much ink it
    // carries.
    float grain;
    float strength;

    // How many texels a row of the state holds, and the paper's shape.
    float across;
    float aspect;

    // What the music is doing, which the look of a mark follows: a thrown
    // filament is drawn finer than one drifting in the flow.
    float burst;
    float detail;
};

float hashed(float n) {
    return fract(sin(n * 12.9898) * 43758.5453);
}

void main() {
    // Which texel holds this filament. Read at the middle of it, so no
    // amount of rounding picks up its neighbour.
    float row = floor(index / across);
    float column = index - row * across;

    vec2 at = (vec2(column, row) + 0.5) / across;
    vec4 state = texture(isAt, at);

    vec2 pos = state.xy;
    float speed = length(state.zw);

    // Fine where it is travelling and heavier where it has slowed, which
    // is what gives a strand a thin tip and a dense core.
    float own = 0.55 + 0.9 * hashed(index + 3.3);
    float fineness = 1.0 / (1.0 + 2.2 * speed);

    float size = grain * own * mix(1.0, 0.55, detail) * fineness;

    // Nothing at all once it is off the paper, so an escaped filament
    // leaves no mark until it is born again.
    float inside = step(-0.15, pos.x) * step(pos.x, 1.15) * step(-0.15, pos.y) *
                   step(pos.y, 1.15);

    v_corner = corner;
    v_weight = strength * inside * (0.45 + 0.55 * fineness);

    vec2 offset = vec2(corner.x * size / aspect, corner.y * size);

    gl_Position = vec4((pos + offset) * 2.0 - 1.0, 0.0, 1.0);
}
