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

// Which part of a drop a filament is, worked out the same way the step
// works it out: from its bundle, through the same hash. See the step for
// why the hash is built the way it is.
float wrappedOne(float x) {
    return x - floor(x * (1.0 / 289.0)) * 289.0;
}

float shuffledOne(float x) {
    return wrappedOne(((x * 34.0) + 1.0) * x);
}

float hashed(float which, float channel) {
    float lo = mod(which, 289.0);
    float hi = mod(floor(which / 289.0), 289.0);

    float first = shuffledOne(lo + shuffledOne(hi + channel * 37.0));
    float second = shuffledOne(first + channel * 91.0);

    return (first + second * 289.0) / (289.0 * 289.0);
}

// These three have to match the step.
const float kPerBundle = 8.0;
const float kOrbitShare = 0.14;
const float kRayShare = 0.07;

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

    // On the resting strands, fading out over the outer part of a strand's
    // reach. These have to match the step's strands. The ink is brightest
    // on the way out and gone well before the end, so the place where a
    // filament leaves the strand for the core again is never seen.
    const float kStrandReach = 0.42;
    float outwards = abs(to.y - core.y) / kStrandReach;
    float ending = 1.0 - smoothstep(0.45, 0.92, outwards);
    float resting_ = clamp(resting, 0.0, 1.0);
    // And brighter overall while they rest: the same ink as plays, laid on
    // two lines instead of over the screen, wants more of it to read. It
    // rises with the gathering, so nothing changes at once.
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

    // A drop is three kinds of line, and they are drawn differently. The
    // loops round the core and the rays are the sharp dark lines; the
    // veils are hardly drawn as lines at all, and mostly laid on the sheet
    // wide and soft, where they spread. On the sheet everything is wider,
    // because what is on it is meant to be soft.
    float carries = 1.0;
    float broad = 1.0;

    if (look > 0.5) {
        // A filament that has stopped is not drawing anything: laid on the
        // sheet over and over in one place it is a black dot, and on the
        // screen it is a speck. So in a drop the ink goes down with
        // movement, which is also how a pen lays it.
        float moving = clamp(span / 0.0025, 0.0, 1.0);
        carries = moving;

        float role = hashed(floor(index / kPerBundle), 30.0);
        bool loop = role < kOrbitShare;
        bool ray = !loop && role < kOrbitShare + kRayShare;

        if (sheet > 0.5) {
            carries *= loop ? 0.3 : (ray ? 0.2 : 1.0);
            broad = loop ? 2.5 : (ray ? 2.0 : 5.0);
        } else {
            // The loops are the boldest thing in a drop, so they are drawn
            // a little wider than a hair.
            carries *= loop ? 1.0 : (ray ? 0.9 : 0.18);
            broad = loop ? 1.7 : 1.0;
        }
    }

    float wanted = lineWidth * 0.5 * thinning * widening * broad;

    // Never thinner than a pixel. A line thinner than that is not a finer
    // line, it is a row of dots, because it only lands on a pixel's middle
    // now and then. So it is drawn a pixel wide carrying as much less ink
    // as it is wider than it wanted to be, which is what a fine line looks
    // like when it is drawn properly.
    float halfWide = max(wanted, pixel * 0.75);
    float thinned = wanted / halfWide;

    // Half a pixel of overlap along the run, so one piece meets the next
    // without a gap where the paper shows through.
    vec2 stretched = heading * halfWide * 0.5;

    vec2 placed = mix(at0 * scale - stretched, to * scale + stretched, corner.x * 0.5 + 0.5) +
                  sideways * (corner.y * halfWide);

    v_across = corner.y;
    v_weight = joined ? strength * carries * thinned * fading * nearness * lit * toward.w / widening *
                            mix(1.0, ending * 1.7, resting_)
                      : 0.0;
    v_place = clamp(to.x, 0.0, 1.0);

    vec2 ndc = (placed / scale) * 2.0 - 1.0;

    gl_Position = vec4(ndc.x, flip > 0.5 ? -ndc.y : ndc.y, 0.0, 1.0);
}
