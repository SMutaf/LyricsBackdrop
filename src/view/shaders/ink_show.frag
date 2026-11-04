#version 440

// The ink, laid over whatever is behind it.
//
// There is no sheet of paper. The wallpaper is the paper, and this pass
// writes only the strands: everywhere there is no ink it writes nothing at
// all, so what the user chose to look at is still what they are looking at.
//
// Two ways of laying them on, and they are opposites rather than colours:
//
//   light  the strands are added to what is behind, so they glow. Nothing
//          is ever darkened. This is what the theme does by default.
//   dark   the strands are laid over what is behind, darkening it the way
//          ink on paper darkens paper. Still no panel: only the strokes.
//
// Both come out of the same sheet of ink quantities, which is why the
// simulation knows nothing about either.

layout(location = 0) in vec2 v_at;
layout(location = 0) out vec4 fragColor;

layout(binding = 1) uniform sampler2D sheet;

layout(std140, binding = 0) uniform buf {
    // Whether the strands are added to what is behind or laid over it,
    // and the colour they are.
    vec4 mode;
    vec4 ink;

    // The far end of a gradient through the ink, and whether there is one.
    vec4 inkTo;
    float gradient;

    // How much to soften the faint strands, and how far the fringe is
    // pulled apart. Either can be nothing.
    float depth;
    float fringe;

    // One pixel of the sheet, so the softening and the fringe are the same
    // size whatever the sheet is.
    vec2 onePixel;

    // How much of all of it is drawn at all.
    float through;
};

// The sheet, softened. Nine samples rather than a real blur: this runs on
// the faint half of the picture, where the difference between a good blur
// and a cheap one cannot be seen.
float softened(vec2 at, float reach) {
    float total = 0.0;

    total += texture(sheet, at).r * 0.25;

    total += texture(sheet, at + vec2(onePixel.x, 0.0) * reach).r * 0.125;
    total += texture(sheet, at - vec2(onePixel.x, 0.0) * reach).r * 0.125;
    total += texture(sheet, at + vec2(0.0, onePixel.y) * reach).r * 0.125;
    total += texture(sheet, at - vec2(0.0, onePixel.y) * reach).r * 0.125;

    total += texture(sheet, at + onePixel * reach).r * 0.0625;
    total += texture(sheet, at - onePixel * reach).r * 0.0625;
    total += texture(sheet, at + vec2(onePixel.x, -onePixel.y) * reach).r * 0.0625;
    total += texture(sheet, at + vec2(-onePixel.x, onePixel.y) * reach).r * 0.0625;

    return total;
}

void main() {
    float sharp = texture(sheet, v_at).r;

    // The faint strands are the far ones, so they are the ones softened.
    // The dense core keeps its edges.
    float amount = sharp;
    if (depth > 0.0) {
        float soft = softened(v_at, 1.0 + depth * 3.0);
        amount = mix(soft, sharp, clamp(sharp * 2.2, 0.0, 1.0));
    }

    amount = clamp(amount, 0.0, 1.0);

    vec3 colour = (gradient > 0.5) ? mix(ink.rgb, inkTo.rgb, clamp(v_at.x, 0.0, 1.0)) : ink.rgb;

    // The wet edge. The two sides of the ink are read a hair apart, so
    // where the ink has an edge the two disagree and a thread of colour
    // shows; where it is solid or empty they agree and nothing does.
    if (fringe > 0.0) {
        vec2 pull = onePixel * fringe * 2.5;

        float warm = clamp(texture(sheet, v_at + pull).r, 0.0, 1.0);
        float cool = clamp(texture(sheet, v_at - pull).r, 0.0, 1.0);

        vec3 split = vec3(warm, amount, cool);
        colour = mix(colour, colour * (0.45 + 1.1 * split), clamp(fringe, 0.0, 1.0));
    }

    float lit = amount * through;

    // Added, by writing no opacity at all. The scene blends premultiplied
    // colour as source plus destination times one-less-the-source-alpha,
    // so an alpha of nothing leaves the wallpaper whole and adds the
    // strands to it.
    if (mode.x < 0.5) {
        fragColor = vec4(colour * lit, 0.0);
        return;
    }

    // Or laid over it, which darkens: the strands carry their own opacity
    // and nothing else does, so the wallpaper shows everywhere between
    // them.
    fragColor = vec4(colour * lit, lit);
}
