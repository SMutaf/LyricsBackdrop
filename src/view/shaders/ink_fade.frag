#version 440

// The veils, carried from one frame to the next.
//
// A drop of ink in water leaves more than lines: what it has already
// shed hangs about as soft grey sheets that spread and pale. That is what
// this keeps. Every frame it reads last frame's sheet, lets it spread a
// little (a small blur, which repeated frame after frame is diffusion),
// carries it a little outwards from the core, and takes some of it away.
//
// Taken away twice over, and that is the whole difference from the sheet
// this project once had and threw out. A share every second on its own
// never reaches nothing, so a little of everything stayed forever and the
// paper went grey. A fixed amount every second as well means anything
// faint enough goes to nothing, and the paper between the veils is clean.

layout(location = 0) in vec2 v_at;
layout(location = 0) out vec4 fragColor;

layout(binding = 1) uniform sampler2D before;

layout(std140, binding = 0) uniform buf {
    // How long this step is, and which way up the rows go: see the record
    // for why that has to be said.
    float dt;
    float flip;

    float aspect;

    // What share of the sheet is still there after a second.
    float keep;

    // Where the core is, on the paper, and one texel of the sheet.
    vec2 core;
    vec2 texel;

    // How fast the veils are carried away from the core, as a share of how
    // far out they already are, every second. The beat pushes it.
    float spread;

    // And how much is cut away every second regardless.
    float cut;

    // How far the ink has gathered, how far round its breath is, whether
    // it gathers into a heart (never, in a drop: it rests in a dot), and
    // how tall the shape it gathers into is.
    float settle;
    float breath;
    float heart;
    float shapeSize;

    // How hard the beat just heard is squeezing the core.
    float pulse;
};

// A little unevenness, so the stain is ink and not a fill.
float grain(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);

    float a = fract(sin(dot(i, vec2(127.1, 311.7))) * 43758.5453);
    float b = fract(sin(dot(i + vec2(1.0, 0.0), vec2(127.1, 311.7))) * 43758.5453);
    float c = fract(sin(dot(i + vec2(0.0, 1.0), vec2(127.1, 311.7))) * 43758.5453);
    float d = fract(sin(dot(i + vec2(1.0, 1.0), vec2(127.1, 311.7))) * 43758.5453);

    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

void main() {
    // The texel this fragment writes, which on this sheet is also the place
    // on the paper: down the paper is down the sheet.
    vec2 me = vec2(v_at.x, flip > 0.5 ? 1.0 - v_at.y : v_at.y);

    // Read from a little nearer the core, so what is here moves out.
    vec2 out_ = me - core;
    vec2 from = me - out_ * spread * dt;

    // A small blur, scaled by how long the step was so a fast machine does
    // not soften the ink more than a slow one.
    float side = clamp(9.0 * dt, 0.0, 0.2);

    float held = texture(before, from).r * (1.0 - 4.0 * side) +
                 (texture(before, from + vec2(texel.x, 0.0)).r +
                  texture(before, from - vec2(texel.x, 0.0)).r +
                  texture(before, from + vec2(0.0, texel.y)).r +
                  texture(before, from - vec2(0.0, texel.y)).r) * side;

    held = held * pow(clamp(keep, 0.0, 1.0), dt) - cut * dt;

    // And when the music has stopped, the dot the ink rests in, as a stain
    // on the sheet: a dark edge and a softer, uneven inside, which
    // breathes. It is put on the sheet rather than over it, so it softens
    // with everything else -- and when the music comes back and the floor
    // it is held at goes, what was the dot is carried off and fades with
    // the rest of the veils.
    float gathered = smoothstep(0.25, 1.0, clamp(settle, 0.0, 1.0));

    // While the music plays, the core is a knot of ink: small, not round,
    // and swollen by every beat. The loops and the strands leave from it,
    // and without it they leave from nowhere.
    {
        vec2 p = vec2((me.x - core.x) * aspect, me.y - core.y);
        // Ragged by direction, read off the direction itself rather than an
        // angle, which would have a seam where it wraps.
        vec2 way = p / max(length(p), 1.0e-5);
        float ragged = 0.6 + 0.8 * grain(way * 1.8 + vec2(4.0 + 1.5 * sin(6.2831853 * breath), 2.0));

        // Small and never solid: a knot the size of the loops' own middle
        // and only ever a grey, so the strands leaving it can still be seen
        // leaving it. Bigger and full, on a dark wallpaper it was a lamp.
        float size = shapeSize * 0.085 * (1.0 + 0.6 * clamp(pulse, 0.0, 1.0)) * ragged;

        float knot = exp(-dot(p, p) / (size * size)) * 0.8 * (1.0 - gathered);
        held = max(held, knot);
    }

    if (gathered > 0.0) {
        float inhale = 0.5 + 0.5 * sin(6.2831853 * breath);
        float tall = shapeSize * (1.0 + 0.06 * inhale);

        vec2 p = vec2((me.x - core.x) * aspect, core.y - me.y) / tall;

        float d = length(p) - 0.5;
        float edge = 0.04;

        // Ink dries darker at its edge than in its middle, which is what
        // makes a drop read as a drop rather than as a shape filled in:
        // pale inside, deepening towards a rim that is not quite even.
        vec2 way = p / max(length(p), 1.0e-5);
        float rough = grain(way * 2.6 + vec2(1.7, 5.0));
        float thick = edge * (0.65 + 0.9 * rough);

        float inside = 1.0 - smoothstep(-thick, thick * 0.5, d);
        float pooled = 0.18 + 0.5 * smoothstep(-0.3, 0.0, d);
        float uneven = 0.7 + 0.6 * grain(p * 7.0 + vec2(3.0, 7.0));
        float rim = exp(-(d * d) / (thick * thick * 1.4));

        float stain = inside * pooled * uneven + rim * 1.6;

        held = max(held, stain * gathered);
    }

    fragColor = vec4(max(held, 0.0));
}
