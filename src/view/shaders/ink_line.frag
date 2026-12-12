#version 440

// One piece of a strand, drawn.
//
// A line a pixel wide is mostly edge, so the edge is all this is about:
// solid down the middle and carried to nothing across the outer half, which
// is what makes a hair-thin line a hair rather than a staircase.

layout(location = 0) in float v_across;
layout(location = 1) in float v_weight;
layout(location = 2) in float v_place;

layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    // How many filaments, how many places each keeps, and which row of its
    // column holds the newest of them.
    float count;
    float trailLength;
    float head;

    // How wide a line is, as a share of the paper's height, and how much
    // ink it carries.
    float lineWidth;
    float strength;

    // The paper's shape, so a line is the same width whichever way it runs.
    float aspect;

    // How much the tail thins, how much fainter a strand is the further it
    // has gone from the core, and how much the faint ones are softened.
    float taper;
    float fallOff;
    float depth;

// Whether a fragment's place down the target runs the opposite way to a
// texel's place down the texture.
//
// On some graphics devices the top of clip space is the first row of the
// framebuffer and on others it is the last, while the first texel of a
// texture is always its first row. Where the two disagree, a pass that
// reads a texture at the place it is writing reads the mirror image of
// where it is writing -- so a record copied over itself comes out upside
// down, one frame at a time, and nothing in it means what it meant.
//
// It is one line of arithmetic and a year of confusion. Whoever draws this
// works it out once and says so here.
    float flip;

    vec2 core;

    // The colour, the colour it runs to, whether it runs to one at all, and
    // whether the strands are added to what is behind them or laid over it.
    vec4 ink;
    vec4 inkTo;
    float gradient;
    float added;

    // How hard the beat just heard is lighting the core.
    float pulse;

    // Whether this is the drawing onto the sheet the veils are kept on
    // rather than onto the screen, and whether the ink is a drop at all.
    float sheet;
    float look;

    // How tall one pixel is, as a share of the paper.
    float pixel;

    // How far the ink is gathered onto the two resting strands, nought
    // when it is not: there a filament fades away as it runs out to a
    // strand's end, rather than going out all at once when it gets there.
    float resting;
};

void main() {
    // Across the line, nothing down the middle and one at the edge.
    float away = abs(v_across);

    // Carried to nothing over the outer half, which is the whole of the
    // smoothing a line this thin needs.
    float lit = 1.0 - smoothstep(0.35, 1.0, away);

    float alpha = lit * v_weight;
    if (alpha <= 0.0) {
        discard;
    }

    // Onto the sheet, it is only how much ink: the colour is put on when
    // the sheet is laid on the paper.
    if (sheet > 0.5) {
        fragColor = vec4(alpha);
        return;
    }

    vec3 colour = (gradient > 0.5) ? mix(ink.rgb, inkTo.rgb, v_place) : ink.rgb;

    // Added to what is behind by writing no opacity at all, or laid over it
    // by carrying its own. The scene blends premultiplied colour as source
    // plus destination times one-less-the-source-alpha, so an alpha of
    // nothing leaves the wallpaper whole and adds the strand to it.
    fragColor = vec4(colour * alpha, (added > 0.5) ? 0.0 : alpha);
}
