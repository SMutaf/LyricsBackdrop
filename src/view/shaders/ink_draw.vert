#version 440

// One filament, as the stroke it made this frame.
//
// Not a dot at where it is now. A filament moving less than its own width
// in a frame would leave a row of separate dots that way, which is what
// made the first attempt at this look like dust. So the quad spans from
// where the filament was to where it is, and the fragment shader rounds
// the two ends off: a stroke, which joins onto the one before it because
// they share an end.
//
// Where it was is simply the other state texture — the one the step has
// not overwritten yet. Nothing extra is stored to get it.

layout(location = 0) in vec2 corner;
layout(location = 1) in float index;

layout(location = 0) out vec2 v_along;
layout(location = 1) out float v_length;
layout(location = 2) out float v_weight;

layout(binding = 1) uniform sampler2D isAt;
layout(binding = 2) uniform sampler2D wasAt;

layout(std140, binding = 0) uniform buf {
    // How wide a stroke is, in the sheet's own units, and how much ink it
    // lays down.
    float markSize;
    float strength;

    // How many texels a row of the state holds, and the sheet's shape.
    float across;
    float aspect;

    // What the music is doing, which the look of a stroke follows.
    float burst;
    float detail;

    // Enough of the step to work out whether this filament was born this
    // frame, because one that was has no previous place worth drawing
    // from.
    float dt;
    float travelled;
    float flow;
    float life;

    // How many filaments are alive at all, and how far the ink has been
    // gathered in.
    float emission;
    float settle;
};

// One of a filament's own numbers, and the thing the first attempt at this
// got wrong.
//
// The obvious hash — the fractional part of a sine of a big number — falls
// apart exactly where this needs it to work. By sixty thousand the argument
// is large enough that single precision cannot tell one filament's from the
// next, so whole blocks of neighbouring filaments come out with the same
// "random" number: born in the same place, thrown the same way, moving as
// one. What that draws is the state texture's own grid marching in
// lockstep, which is what it really did draw.
//
// This is built out of the same permutation the noise uses: a polynomial
// over a small range, which keeps its meaning where a sine of a large
// number loses it. The index is split so neither half is ever big enough to
// matter, and the channel says which of a filament's numbers is being asked
// for, so that no two of them are the same number.
//
// It is all floats on purpose. Bit mixing would be shorter, and unsigned
// integers are not in the oldest shading language this is baked for.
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

// And one belonging to a pair, for something a whole stream shares at a
// particular moment.
float hashedPair(float first, float second) {
    return hashed(first * 289.0 + mod(second, 289.0), 17.0);
}

void main() {
    float row = floor(index / across);
    float column = index - row * across;

    vec2 at = (vec2(column, row) + 0.5) / across;

    vec2 now = texture(isAt, at).xy;
    vec2 before = texture(wasAt, at).xy;

    // The step puts a filament that stopped being a number back at the
    // core, but the frame it does that on still has the old one here, and
    // a quad built out of it is a triangle the card may rasterise as
    // anything at all. So it is caught here too.
    bool real = dot(now, now) < 16.0 && dot(before, before) < 16.0;

    // Nothing here is worked out from the index except how big the mark is,
    // and a wrong answer to that is a mark a little off its size.
    //
    // It used to ask the index which filaments were parked and which had
    // just been born. That meant agreeing with the step about which texel
    // holds which filament, and the two did not agree — so the parked ones
    // were drawn and the moving ones were skipped, which drew a solid
    // block of thousands of filaments stacked on the core. Now the only
    // question asked is of the texel itself: where is this, and where was
    // it.
    //
    // Off the sheet is as good as not there, which is where a parked
    // filament is kept.
    bool inside = now.x > -0.15 && now.x < 1.15 && now.y > -0.15 && now.y < 1.15;

    // Finer where it is travelling fast, which is what gives a stroke a
    // thin tip and leaves the weight at the core.
    vec2 scale = vec2(aspect, 1.0);
    float travelledHere = length((now - before) * scale);

    float own = 0.6 + 0.8 * hashed(index, 7.0);
    float fineness = 1.0 / (1.0 + 26.0 * travelledHere);

    float radius = markSize * own * mix(1.0, 0.7, detail) * (0.55 + 0.45 * fineness);

    // The stroke, in a frame where it runs along x from nothing to its own
    // length and is one unit wide either side.
    vec2 from = before * scale;
    vec2 to = now * scale;

    vec2 run = to - from;
    float span = length(run);

    // However far a filament went, the mark it leaves is a stroke rather
    // than a streak across the screen. A frame that stalled, a throw at
    // its hardest, or a filament born this frame a long way from where it
    // died must not draw a line from one side to the other.
    const float kLongestStroke = 0.06;
    if (span > kLongestStroke) {
        run *= kLongestStroke / span;
        span = kLongestStroke;
        from = to - run;
    }

    vec2 heading = span > 1e-6 ? run / span : vec2(1.0, 0.0);
    vec2 across2 = vec2(-heading.y, heading.x);

    float lengthInWidths = span / max(radius, 1e-6);

    float u = corner.x < 0.0 ? -1.0 : lengthInWidths + 1.0;
    float w = corner.y;

    vec2 placed = from + heading * (u * radius) + across2 * (w * radius);

    v_along = vec2(u, w);
    v_length = lengthInWidths;
    v_weight = (inside && real) ? strength * (0.5 + 0.5 * fineness) : 0.0;

    gl_Position = vec4((placed / scale) * 2.0 - 1.0, 0.0, 1.0);
}
