#version 440

// One piece of one strand: the line between two places a filament has been.
//
// A strand is not a smear left on a sheet any more. Every filament keeps the
// last few dozen places it has been, and the strand is the polyline through
// them -- so it is a line, hair thin, the same thickness along its length,
// with clean paper between one strand and the next. That is the whole reason
// this was rewritten: a washed sheet can only ever give a haze.
//
// The piece thins and fades towards the tail, so a strand reads as something
// drawn in a direction rather than as a stroke lying there, and the whole of
// it dims with distance from the core, which is what keeps the core the
// brightest thing in the picture.

// Which filament and which piece of its trail, and which corner of that
// piece's quad. Where the piece is is read out of the history as it is
// drawn, so none of this changes between frames.
layout(location = 0) in vec2 what;
layout(location = 1) in vec2 corner;

layout(location = 0) out float v_across;
layout(location = 1) out float v_weight;
layout(location = 2) out float v_place;

layout(binding = 1) uniform sampler2D history;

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
};

// The longest piece worth drawing, as a share of the paper. A filament that
// died out in the corner and was born again at the core has one piece of
// trail joining the two, and that piece is a line across the picture.
const float kLongestPiece = 0.09;

void main() {
    float index = what.x;
    float piece = what.y;

    // Round the column: the newest place is at the head, and the piece
    // counts backwards from it.
    float newer = mod(head - piece + trailLength * 2.0, trailLength);
    float older = mod(newer - 1.0 + trailLength, trailLength);

    float column = (index + 0.5) / count;

    vec4 toward = texture(history, vec2(column, (newer + 0.5) / trailLength));
    vec4 from = texture(history, vec2(column, (older + 0.5) / trailLength));

    vec2 to = toward.xy;
    vec2 at0 = from.xy;

    // Drawn only where both ends are a filament that was in use, and only
    // where the two are near enough to each other to be one journey.
    bool joined = toward.z > 0.5 && from.z > 0.5;

    vec2 scale = vec2(aspect, 1.0);
    vec2 run = (to - at0) * scale;
    float span = length(run);

    if (span > kLongestPiece) {
        joined = false;
    }

    vec2 heading = span > 1e-6 ? run / span : vec2(1.0, 0.0);
    vec2 sideways = vec2(-heading.y, heading.x);

    // Thinner and fainter towards the tail, so a strand has a direction.
    float along = clamp(piece / max(trailLength - 1.0, 1.0), 0.0, 1.0);
    float thinning = mix(1.0, 1.0 - clamp(taper, 0.0, 1.0), along);

    // Fading straight, not squared. Squared takes the back two thirds of a
    // strand away altogether, which leaves a spike out of the core where
    // there should be a thread.
    float fading = mix(1.0, 0.12, along);

    // And fainter the further from the core it has gone.
    float away = length((to - core) * scale);
    float nearness = 1.0 / (1.0 + fallOff * away * away * 12.0);

    // The beat lights the core, and only the core: a flash over the whole
    // picture is a flash, where a knot that answers and strands that carry
    // on is ink being struck.
    float lit = 1.0 + 1.6 * clamp(pulse, 0.0, 1.0) * nearness * nearness;

    // The faint ones can be softened a little, which is the only blur there
    // is: a wider line carrying the same ink, so it is dimmer as well as
    // softer and the strand sinks behind the sharp ones rather than
    // smudging over them. At nothing, every strand is as sharp as the rest.
    float sunk = depth * (1.0 - nearness);
    float widening = 1.0 + 3.0 * sunk;

    float halfWide = max(lineWidth * 0.5 * thinning * widening, 0.00006);

    // Half a pixel of overlap along the run, so one piece meets the next
    // without a gap where the paper shows through.
    vec2 stretched = heading * halfWide * 0.5;

    vec2 placed = mix(at0 * scale - stretched, to * scale + stretched, corner.x * 0.5 + 0.5) +
                  sideways * (corner.y * halfWide);

    v_across = corner.y;
    v_weight = joined ? strength * fading * nearness * lit * toward.w / widening : 0.0;
    v_place = clamp(to.x, 0.0, 1.0);

    vec2 ndc = (placed / scale) * 2.0 - 1.0;

    gl_Position = vec4(ndc.x, flip > 0.5 ? -ndc.y : ndc.y, 0.0, 1.0);
}
