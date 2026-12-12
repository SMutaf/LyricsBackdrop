#version 440

// One step of the ink.
//
// Every filament is one texel of a float texture holding where it is and
// how fast it is going. This pass reads the texture it was in last frame
// and writes where everything has got to, into the other one; next frame
// the two swap over. Nothing here starts from a resting place â€” a filament
// carries on from wherever it was, which is the whole reason the ink flows
// rather than pulsing.
//
// What moves them is curl noise: the curl of a noise field, which has no
// sources or sinks, so ink carried by it never piles up or thins out into
// nothing. The technique is the one from the curl-noise particle work
// credited in THIRD_PARTY_NOTICES.md, and the noise itself is the simplex
// noise credited there too.

layout(location = 0) in vec2 v_at;
layout(location = 0) out vec4 fragColor;

layout(binding = 1) uniform sampler2D wasAt;

layout(std140, binding = 0) uniform buf {
    // How long a step is, and how far the flow has carried altogether. Not
    // called step: that is the name of a function this shader needs.
    float dt;
    float travelled;

    // What the music is doing.
    float burst;
    float flow;
    float turbulence;
    float detail;

    // Where filaments are born, and how wide that birthplace is.
    vec2 core;
    float spark;

    // How long one lives, in units of how far the flow has travelled, and
    // how many filaments there are.
    float life;
    float count;

    // The paper's shape, so that a round splash is round on a wide screen.
    float aspect;

    // How far the ink has been gathered back into the core, from loose at
    // nothing to a tight cluster at one, and how far round that cluster's
    // breath has gone.
    float settle;
    float breath;

    // How many filaments are alive at all, and how much of a burst travels
    // together rather than every which way.
    float emission;
    float coherence;

    // How big the curling is. Small numbers are long sweeping curves.
    float noiseScale;


    // How far the field itself has turned over, which is slow and has
    // nothing to do with how fast the ink is running: a filament has to be
    // able to follow one vortex round rather than find it gone.
    float drift;

    // How hard the beat just heard is squeezing the core.
    float pulse;

    // How far the core is drawn in and how far it is pulled out of round.
    // A swell closes it up; the beat and the drop open it out.
    float squeeze;
    float stretch;

    // How much the ink is drifting towards the core of its own accord,
    // which is what a held passage looks like: the flow slowed right down
    // and everything slowly coming home.
    float gather;

    // A drop lights a few of the filaments already out on the paper, and
    // bundles born while they burn leave from where those filaments are
    // rather than from the core. How brightly they are burning, how many
    // there are, and which burst this is -- the last so that a different
    // handful is lit each time.
    float secondary;
    float secondaryCount;
    float secondaryEpoch;

    // One for a heart, nought for a dot: what the ink gathers into when
    // the music stops, and the shape of the core it leaves while it plays.
    float heart;

    // One for a drop of ink in water, nought for the older bare filaments.
    float look;
};

// --- noise ---------------------------------------------------------------

vec3 wrapped(vec3 x) {
    return x - floor(x * (1.0 / 289.0)) * 289.0;
}

vec4 wrapped(vec4 x) {
    return x - floor(x * (1.0 / 289.0)) * 289.0;
}

vec4 shuffled(vec4 x) {
    return wrapped(((x * 34.0) + 1.0) * x);
}

vec4 roughInverseSqrt(vec4 r) {
    return 1.79284291400159 - 0.85373472095314 * r;
}

float noiseAt(vec3 v) {
    const vec2 C = vec2(1.0 / 6.0, 1.0 / 3.0);
    const vec4 D = vec4(0.0, 0.5, 1.0, 2.0);

    vec3 i = floor(v + dot(v, C.yyy));
    vec3 x0 = v - i + dot(i, C.xxx);

    vec3 g = step(x0.yzx, x0.xyz);
    vec3 l = 1.0 - g;
    vec3 i1 = min(g.xyz, l.zxy);
    vec3 i2 = max(g.xyz, l.zxy);

    vec3 x1 = x0 - i1 + C.xxx;
    vec3 x2 = x0 - i2 + C.yyy;
    vec3 x3 = x0 - D.yyy;

    i = wrapped(i);
    vec4 p = shuffled(shuffled(shuffled(i.z + vec4(0.0, i1.z, i2.z, 1.0)) + i.y +
                               vec4(0.0, i1.y, i2.y, 1.0)) +
                      i.x + vec4(0.0, i1.x, i2.x, 1.0));

    float seventh = 0.142857142857;
    vec3 ns = seventh * D.wyz - D.xzx;

    vec4 j = p - 49.0 * floor(p * ns.z * ns.z);

    vec4 xp = floor(j * ns.z);
    vec4 yp = floor(j - 7.0 * xp);

    vec4 x = xp * ns.x + ns.yyyy;
    vec4 y = yp * ns.x + ns.yyyy;
    vec4 h = 1.0 - abs(x) - abs(y);

    vec4 b0 = vec4(x.xy, y.xy);
    vec4 b1 = vec4(x.zw, y.zw);

    vec4 s0 = floor(b0) * 2.0 + 1.0;
    vec4 s1 = floor(b1) * 2.0 + 1.0;
    vec4 sh = -step(h, vec4(0.0));

    vec4 a0 = b0.xzyw + s0.xzyw * sh.xxyy;
    vec4 a1 = b1.xzyw + s1.xzyw * sh.zzww;

    vec3 p0 = vec3(a0.xy, h.x);
    vec3 p1 = vec3(a0.zw, h.y);
    vec3 p2 = vec3(a1.xy, h.z);
    vec3 p3 = vec3(a1.zw, h.w);

    vec4 norm = roughInverseSqrt(vec4(dot(p0, p0), dot(p1, p1), dot(p2, p2), dot(p3, p3)));
    p0 *= norm.x;
    p1 *= norm.y;
    p2 *= norm.z;
    p3 *= norm.w;

    vec4 m = max(0.6 - vec4(dot(x0, x0), dot(x1, x1), dot(x2, x2), dot(x3, x3)), 0.0);
    m = m * m;

    return 42.0 * dot(m * m, vec4(dot(p0, x0), dot(p1, x1), dot(p2, x2), dot(p3, x3)));
}

// The curl of the noise field, in the shape of the screen rather than in
// the shape of the numbers. A vortex has to be round on a wide monitor,
// which it is not if the field is sampled in a square that has been
// stretched to fit.
//
// A field made this way has nothing flowing into it and nothing flowing
// out, which is what keeps ink carried by it in strands rather than in
// clumps and holes.
vec2 curlAt(vec2 at, float when, float fineness) {
    const float apart = 0.002;

    vec2 shaped = vec2(at.x * aspect, at.y);

    float up = noiseAt(vec3(shaped.x, shaped.y + apart, when) * fineness);
    float down = noiseAt(vec3(shaped.x, shaped.y - apart, when) * fineness);
    float right = noiseAt(vec3(shaped.x + apart, shaped.y, when) * fineness);
    float left = noiseAt(vec3(shaped.x - apart, shaped.y, when) * fineness);

    return vec2(up - down, left - right) / (2.0 * apart * fineness);
}

// --- odds and ends -------------------------------------------------------

// A heart about two across with its middle at nought, in the paper's own
// way up: down the screen is larger. The classic curve, with t going once
// round it, nudged so the middle of the shape sits on the core. Every ray
// out of the middle crosses it once, so a point on it scaled towards the
// middle is always inside.
vec2 heartAt(float t) {
    float s = sin(t);
    float up = 13.0 * cos(t) - 5.0 * cos(2.0 * t) - 2.0 * cos(3.0 * t) - cos(4.0 * t);

    return vec2(s * s * s, -(up + 2.5) / 15.0);
}

// How big the heart is against the core's own size. Bigger than the dot,
// because a heart a few pixels across is a blot.
const float kHeartSize = 2.2;

// One of a filament's own numbers, and the thing the first attempt at this
// got wrong.
//
// The obvious hash â€” the fractional part of a sine of a big number â€” falls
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

// And one belonging to a pair, for something a whole bundle shares at a
// particular moment.
float hashedPair(float first, float second) {
    return hashed(first * 289.0 + mod(second, 289.0), 17.0);
}

// A place inside the heart, evenly over its area, for the filament with
// this index. Scaling a point on the outline in towards the middle fills
// it too, but the curve spends most of its length near the middle line,
// so that heart has a bright seam down the centre. So places are drawn
// from a box around it until one lands inside -- a dozen tries, which
// fail together about one time in a few hundred thousand, and then the middle.
//
// Inside is the plainest heart there is, with y up: two round lobes, and
// below them the point, which is what is between the two lines running
// from the tip at the bottom out to where the lobes are widest. The lobes
// overlap only a little, so the cleft between them is a wide V -- a few
// dozen pixels of grain is all this ever is, and a narrow cleft
// disappears into the grain and leaves a triangle.
vec2 insideHeart(float index) {
    const vec2 lobe = vec2(0.45, 0.3);
    const float round = 0.55;

    for (int attempt = 0; attempt < 12; ++attempt) {
        float x = hashed(index, 20.0 + float(attempt)) * 2.0 - 1.0;
        float y = hashed(index, 40.0 + float(attempt)) * 1.85 - 1.0;

        vec2 fromLobe = vec2(abs(x), y) - lobe;
        bool inLobe = dot(fromLobe, fromLobe) <= round * round;
        bool inPoint = y <= lobe.y && abs(x) <= (y + 1.0) * (lobe.x + round) / (lobe.y + 1.0);

        if (inLobe || inPoint) {
            return vec2(x, -(y + 0.07));
        }
    }

    return vec2(0.0);
}

// Where a filament of the bare filaments belongs while the music is
// stopped: on one of two strands that wind round each other, running up and
// down out of the core and thinning away at their ends.
//
// Each filament has a strand, a way (up or down) and a place along it, and
// the place moves outwards with the breath, a whole length in one breath,
// so the strands flow slowly out of the core. Reaching the end it starts
// again at the core: the line between the two is far too long to be drawn,
// so it simply appears there.
//
// All three from the filament's own number rather than from the hash. On
// the graphics card the hash is worked in single precision, and at the
// channels these first used it is badly lopsided: one pairing of strand and
// way came up a dozen times as often as another, so one strand ran mostly
// up and the other mostly down, each bright on one side of the core and
// faint on the other, with a line across the middle where they met. From
// the number, the strand and the way take turns, so every bundle of eight
// has each pairing twice, and the place along steps on by the golden ratio,
// which spreads any run of them as evenly as anything can.
const float kStrandStart = 0.08;

// How far out along its strand a filament is, from a little before the
// core to the end.
float strandAlong(float index) {
    return fract(fract(index * 0.6180340) + breath);
}

vec2 strandsAt(float index) {
    const float kReach = 0.42;
    const float kWidth = 0.062;
    const float kTwists = 0.85;

    float strand = mod(index, 2.0);
    float way = mod(floor(index * 0.5), 2.0) < 0.5 ? 1.0 : -1.0;

    // Outwards with the breath. Whole turns of it only, as it wraps.
    //
    // And starting a little on the far side of the core, so it is already
    // under way as it passes through it. Started at the core itself, all
    // that was there were the faint ends of trails, the heads all being a
    // little way out, and the middle showed as a line.
    float along = strandAlong(index);
    float signed_ = along * (1.0 + kStrandStart) - kStrandStart;
    float out_ = abs(signed_);
    float y = way * signed_ * kReach;

    // Round each other: the two strands half a turn apart. Wound by how far
    // out a filament is rather than by where it is up the screen, so the
    // halves above and below the core mirror each other. The winding stays
    // where it is, only swaying a little with the breath: turning, it swept
    // the strands sideways through the ink, and every thread's trail crossed
    // its strand as a hatching. Still, the ink runs along the strands and
    // the trails are the strands. The sway winds them a little tighter and
    // looser rather than turning them, so the core stays where the strands
    // are widest apart: turned, the two halves met there in a point.
    float sway = 1.0 + 0.08 * sin(6.2831853 * breath);
    // A quarter turn in, so the core is where the strands are widest
    // apart: the two halves meet there flat and run on into each other,
    // where crossing at the core they met in a point.
    float angle = 6.2831853 * (kTwists * sway * out_ + 0.5 * strand + 0.25);

    // Wider where they part than where they cross, a little narrower out
    // at the ends, and each filament a hair off its strand so a strand is
    // a few threads rather than one.
    // Narrowing as the square of the way out, so it starts level and the
    // two halves meet at the core without a corner.
    float wide = kWidth * (1.0 - 0.35 * out_ * out_);
    float x = sin(angle) * wide + (fract(index * 0.7548777) - 0.5) * 0.0035;

    // Out at the ends the threads loosen and part, which is what reads as
    // the strand thinning away rather than stopping.
    float loose = smoothstep(0.6, 1.0, out_);
    x += (fract(index * 0.5698403) - 0.5) * 0.03 * loose;

    return core + vec2(x / aspect, y);
}

// Where a filament belongs once the ink has gathered: its own place in the
// breathing dot or heart, or, for the bare filaments, on the two strands.
vec2 restingAt(float index) {
    if (look < 0.5 && heart < 0.5) {
        return strandsAt(index);
    }

    // One slow breath for the whole dot, and a small one: it eases
    // a little larger and back, which is enough to say it is
    // waiting rather than gone, and not so much that it is
    // something to watch.
    float inhale = 0.5 + 0.5 * sin(6.2831853 * breath);
    float bigger = look > 0.5 ? 1.45 : 1.0;
    float size = heart > 0.5 ? spark * kHeartSize * bigger * (1.0 + 0.1 * inhale)
                             : spark * bigger * (1.2 + 0.15 * inhale);

    // A place of its own, evenly over the disc: a square root, or
    // the middle crowds. It does not go round the dot.
    //
    // Both from the two halves of one hash rather than from two
    // channels: two channels of this hash are shifted copies of one
    // permutation, and a disc laid out from them comes out as a
    // spiral, which is a pattern where there should be a texture.
    float placed = hashed(index, 8.0);
    float around = 6.2831853 * placed;
    float depth = sqrt(fract(placed * 289.0));

    // Only a small slow circle about that place, once a breath, so
    // each strand stays a short soft curl rather than a still point
    // with nothing to draw. Whole turns of the breath only: it
    // wraps from one to nought, and anything else would jump.
    float circling = 6.2831853 * (breath + hashed(index, 13.0));

    // On the disc, or anywhere inside the heart.
    vec2 shape = heart > 0.5 ? insideHeart(index) : vec2(cos(around), sin(around)) * depth;

    // And a heart has an edge. Filled evenly and nothing else, a few
    // thousand grains of it read as a blot with a point -- the lobes and
    // the dip between them are only there if something draws round them.
    // So a share of the ink lies on the outline itself, just inside it.
    if (heart > 0.5 && hashed(index, 50.0) < 0.38) {
        float round_ = fract(placed * 289.0 * 17.0);
        shape = heartAt(6.2831853 * round_) * (0.96 - 0.05 * hashed(index, 51.0));
    }

    return core + vec2(shape.x / aspect, shape.y) * size +
           vec2(cos(circling) / aspect, sin(circling)) * spark * 0.12;
}

// --- a drop ---------------------------------------------------------------
//
// A drop of ink is three things, and every bundle is one of them for as
// long as it exists: a loop circling the core, a ray thrown out on a beat,
// or a veil drifting off on the flow. Most are veils. Which one a bundle is
// is worked out from its number, the same way the drawing works it out.
const float kOrbitShare = 0.14;
const float kRayShare = 0.07;

// The way the ink is mostly going at the moment.
//
// A drop is not a sea urchin. Ink thrown evenly every way is a ball with
// a fringe, the same from every side and so nothing to look at; ink in
// water goes off in two or three directions at once and leaves the rest of
// the paper empty. So there is a main way, which turns slowly round, and
// a second and a third that some of the ink takes instead.
float lobeTurn(float bundle, float when) {
    float main_ = 6.2831853 * (0.13 + drift * 0.6);
    float pick = hashedPair(bundle, when + 3.0);

    float base = pick < 0.55 ? main_ : (pick < 0.85 ? main_ + 2.5 : main_ - 2.1);

    return base + (hashedPair(bundle, when + 5.0) - 0.5) * 1.5;
}

// Where a filament of a loop is.
//
// A loop is a circle in a plane that is tipped over and turning, seen
// from the front: an ellipse that opens and closes as it turns, which is
// what reads as a thing going round the core in depth rather than as a
// circle painted on the glass. Most are small, which is what makes the
// core a dark knot; a few are big, and those are the loops thrown round
// the knot. Each filament of a bundle is a little way round from the
// next, so a bundle draws most of its loop at once.
//
// It is placed rather than flown. A loop has to close, and anything
// carried by a field drifts off it in a turn or two.
vec2 orbitAt(float index, float bundle, float t) {
    float big = hashed(bundle, 32.0);
    big = big * big * big;

    // The filaments of one loop barely differ in size, so they draw over
    // one another into a single bold line rather than a row of hairs.
    float radius = spark * (0.35 + 2.6 * big) * (0.97 + 0.06 * hashed(index, 31.0));

    // The beat throws the loops out and the drop throws them further; a
    // swell draws them in. Bigger loops answer more, so the knot stays a
    // knot while what is round it opens.
    radius *= 1.0 + (0.9 * burst + 0.7 * stretch) * (0.3 + big) - 0.3 * squeeze;

    // And they close up into the shape the ink rests in as it gathers.
    radius *= 1.0 - clamp(settle, 0.0, 1.0);

    // Small ones turn fast and big ones slowly, either way round.
    float way = hashed(bundle, 34.0) < 0.5 ? -1.0 : 1.0;
    float rate = (3.5 + 3.5 * hashed(bundle, 33.0)) * mix(1.4, 0.75, big) * way;

    float round_ = rate * t + 6.2831853 * (hashed(bundle, 36.0) + 0.14 * hashed(index, 35.0));

    // The plane it is in, tipped and turning.
    float facing = 6.2831853 * hashed(bundle, 37.0) + 0.07 * t * way;
    float tipped = 3.1415927 * hashed(bundle, 38.0) + 0.11 * t;

    vec2 u = vec2(cos(facing), sin(facing));
    vec2 v = vec2(-sin(facing) * cos(tipped), cos(facing) * cos(tipped)) *
             (0.45 + 0.55 * hashed(bundle, 42.0));

    // Not quite round, so a loop is drawn by a hand rather than a compass.
    float wobble = 1.0 + 0.4 * sin(2.0 * round_ + 6.2831853 * hashed(bundle, 39.0)) +
                   0.15 * sin(3.0 * round_ + 6.2831853 * hashed(bundle, 43.0));

    vec2 around = radius * wobble * (cos(round_) * u + sin(round_) * v);

    // Not all on the one centre either.
    vec2 off = (vec2(hashed(bundle, 40.0), hashed(bundle, 41.0)) - 0.5) * spark * (1.0 + 3.0 * big);

    vec2 shaped = around + off;

    return core + vec2(shaped.x / aspect, shaped.y);
}

// How much of a screen a filament crosses in a second at the flow it was
// given, and how quickly it gives up a throw and joins the flow.
//
// It is a very small share, and it has to be. What a strand looks like is
// decided by how far a filament gets in one frame against how big a turn of
// the field is: a step the size of a vortex draws a scribble, a step a
// fiftieth of one draws a curve. The curl itself comes out around ten, so
// the share that turns it into a sensible number of pixels a frame is
// small. Measured, not guessed: a filament should move about five pixels of
// a tall screen between one place in its record and the next.
//
// The drag is the other half of the character. Ink dropped into water is
// not thrown: it is pushed for a moment and then it goes wherever the water
// is going. At eight settles a second a beat's throw is nine tenths gone
// within a quarter of a second, so what a beat draws is one short dart out
// of the core and then nothing but the field -- and the field curls, so
// what follows the dart is a curl. Weak drag is what made these read as
// flung balls going in straight lines.
const float kFlowShare = 0.03;
const float kSettlesPerSecond = 8.0;

// How many filaments share a bundle.
//
// A bundle is born at one moment, from one spot, going one way, reading the
// field at one offset, so its filaments run side by side and read as a
// single translucent ribbon rather than as eight separate hairs. Ribbons
// and loops are what the reference is made of; lone hairs are what a cloud
// of independent particles gives.
// How fast the ink opens out from the core, as a share of the flow. See
// the spreading in the step below for why there has to be any at all.
const float kSpreadShare = 0.035;

const float kPerBundle = 8.0;

// What share of the bundles coming up for rebirth leave from a secondary
// emitter rather than from the core, at the height of a burst.
const float kSecondaryShare = 0.55;

// Where a filament waits when it is not in use. Far enough off the sheet
// that nothing draws it and nothing has to be told not to.
const vec2 kParked = vec2(-10.0, -10.0);

// And how far from the core counts as gone. Well past the corners of any
// sheet, so nothing still worth drawing is ever given up on.
const float kLost = 3.0;

void main() {
    // The state is one texel tall, and that is on purpose.
    //
    // Laid out as a square it has to be read back and forth between a place
    // in the target and a place in the texture, and the two do not count
    // down the screen the same way on every graphics device. Get that wrong
    // and the two textures it takes turns in disagree about which texel
    // holds which filament: every other frame a filament is somebody else,
    // and the record of where it has been is two journeys interleaved. A
    // row of texels cannot have that question.
    vec4 was = texture(wasAt, vec2(v_at.x, 0.5));

    vec2 pos = was.xy;
    vec2 vel = was.zw;

    // Which filament this texel holds, and the numbers that are its own
    // for as long as it exists.
    float index = floor(v_at.x * count);
    float offset = hashed(index, 1.0);
    float spin = hashed(index, 2.0);

    // Not all of them are alive. Turning the rate down leaves the rest
    // parked, which is how the ink is thinned without drawing fewer
    // filaments badly.
    //
    // Parked well off the sheet rather than at the core. Whoever draws
    // these does not get to be told which ones are parked â€” it reads a
    // texel, and which filament a texel holds is a thing the two of us
    // have to agree about, which is exactly the sort of agreement that
    // breaks quietly. Out here nothing has to agree: a filament off the
    // sheet is not drawn because it is off the sheet.
    // Which bundle this filament belongs to, and whether that bundle is in
    // use at all. The emission rate thins the ink a bundle at a time and
    // not a filament at a time: half a bundle is a ribbon with a hole in
    // it, where whole bundles on or off is simply fewer ribbons.
    float bundle = floor(index / kPerBundle);

    // The same bundles are in use at rest as while the music plays. Taking
    // more into use as the ink gathered brought half the ink in from off
    // the sheet, where it waits, to land on the strands all at once, and put
    // it all away again in one frame when the song started. The strands are
    // drawn brighter at rest instead; see the line.
    bool strands = look < 0.5 && heart < 0.5;

    if (hashed(bundle, 3.0) > emission) {
        fragColor = vec4(kParked, 0.0, 0.0);
        return;
    }

    float role = hashed(bundle, 30.0);
    bool drop_ = look > 0.5;
    bool loop = drop_ && role < kOrbitShare;
    bool ray = drop_ && !loop && role < kOrbitShare + kRayShare;

    // A loop is placed, not flown: see orbitAt. Its clock is how far the
    // flow has travelled, so loud passages turn it faster without it ever
    // jumping. Gathering, it is drawn into its place in the resting shape.
    if (loop) {
        vec2 going = orbitAt(index, bundle, travelled / 2.6);

        // A shiver from the fine field on top, so a loop is not a wire.
        going += curlAt(going + vec2(5.0, 3.0), drift * 4.0, noiseScale * 5.0) *
                 (0.0004 + 0.0012 * detail);

        float gathered = smoothstep(0.0, 1.0, clamp(settle, 0.0, 1.0));
        vec2 placed = gathered > 0.0 ? mix(going, restingAt(index), gathered) : going;

        fragColor = vec4(placed, 0.0, 0.0);
        return;
    }

    // A bundle is reborn all at once, not filament by filament. That is
    // the difference between ink and haze: eight filaments released
    // together from the same spot in the same direction travel as one
    // ribbon and curl as one ribbon. Released a few at a time they are a
    // drizzle, and a drizzle of trails is a grey wash however it is tuned.
    //
    // So how long a filament lives and when it is born belong to its
    // bundle rather than to itself, with a hair of its own on top so the
    // leading edge of a ribbon is an edge and not a ruled line.
    float ownLife = life * (0.7 + 0.6 * hashed(bundle, 5.0)) * (ray ? 0.22 : 1.0);
    float born0 = hashed(bundle, 1.0) + 0.004 * offset;

    float now = (travelled + born0 * ownLife) / ownLife;
    float before = (travelled - flow * dt + born0 * ownLife) / ownLife;

    bool born = floor(now) != floor(before);

    // Is this bundle one a drop sent out from somewhere else?
    //
    // Where a secondary burst comes from is the one thing the engine
    // driving this cannot decide: it does not know where a single
    // filament is, and this does. So the engine says when and how hard
    // and gives each burst a number of its own, and which filaments are
    // lit is worked out here from that number -- a different handful each
    // time.
    //
    // While a burst is alive, a share of the bundles coming up for rebirth
    // leave from one of those filaments instead of from the core. Not a
    // handful of bundles forced out on the frame it lands: that is a few
    // dozen filaments among thousands and nobody can see it. A share of
    // every rebirth for a second is a few points on the paper that visibly
    // throw ink of their own, which is what a drop setting off the ink
    // already out there looks like.
    vec2 from = core;
    float own = 1.0;
    bool fromElsewhere = false;

    if (secondary > 0.01 && secondaryCount >= 1.0 && hashed(bundle, 12.0) < kSecondaryShare *
                                                                                secondary) {
        float slot = floor(hashedPair(bundle, secondaryEpoch) * secondaryCount);
        float which =
            floor(hashedPair(slot + 1.0, secondaryEpoch + 7.0) * max(count - 1.0, 1.0));

        vec2 lit = texture(wasAt, vec2((which + 0.5) / count, 0.5)).xy;

        // Far enough out to be somewhere else, and on the sheet. A
        // filament that is parked, or still inside the core, is not worth
        // leaving from -- those bundles leave from the core like any
        // other.
        float outBy = length((lit - core) * vec2(aspect, 1.0));
        bool worthIt = outBy > spark * 3.0 && lit.x > -0.2 && lit.x < 1.2 && lit.y > -0.2 &&
                       lit.y < 1.2;

        if (worthIt) {
            from = lit;
            fromElsewhere = true;

            // Smaller than the core's own and fading with the burst, so it
            // reads as something the drop set off rather than as a second
            // core.
            own = 0.5 + 0.3 * secondary;
        }
    }

    // Nothing has ever been here. It waits, parked, until its bundle's own
    // moment comes round -- which is within one life, and staggered, so the
    // ink gathers itself over a second instead of every bundle in the
    // picture being born on the same frame in the same place. That first
    // frame was a white disc and nothing else.
    if (!born && was == vec4(0.0)) {
        fragColor = vec4(kParked, 0.0, 0.0);
        return;
    }

    if (born) {
        // The direction the whole bundle is leaving in, and this
        // filament's own, mixed by how coherent a burst was asked to be.
        float ofTheBundle = hashedPair(bundle, floor(now)) * 6.2831853;
        float ofItsOwn = spin * 6.2831853;

        float turn = mix(ofItsOwn, ofTheBundle, clamp(coherence, 0.0, 1.0));

        // In a drop the ink goes the ways the drop is going, not every way.
        if (drop_ && !fromElsewhere) {
            turn = lobeTurn(bundle, floor(now)) + (spin - 0.5) * 0.25 * (1.0 - coherence);
        }

        // A ray is thrown by a beat or not at all. One that comes up for
        // rebirth while nothing is being struck waits for its next turn,
        // so the long lines are the beats and nothing else.
        if (ray && burst < 0.3 && settle < 0.5) {
            fragColor = vec4(kParked, 0.0, 0.0);
            return;
        }

        // Abreast, not in a clump.
        //
        // A bundle born over a disc and sent off in one direction fans out
        // into a wedge, and a wedge of eight lines a pixel apart is not a
        // ribbon, it is moire. Born side by side across the way they are
        // going, with the same speed, they stay side by side: eight hairs
        // you can follow, a ribbon when they are close and a veil when the
        // flow has drawn them apart.
        vec2 heading = vec2(cos(turn), sin(turn));

        // With a heart, the core is a heart: a bundle leaves from a place
        // on its outline and heads straight out through it, so what the
        // music scatters is a heart coming apart rather than a round
        // splash. Not a secondary burst, which leaves from where it was
        // lit.
        vec2 onOutline = vec2(0.0);

        if (heart > 0.5 && !fromElsewhere && !drop_) {
            vec2 outline = heartAt(turn);
            heading = length(outline) > 1.0e-4 ? normalize(outline) : vec2(0.0, 1.0);
            onOutline = outline * spark * kHeartSize * (1.0 - 0.5 * squeeze);
        }

        vec2 sideways = vec2(-heading.y, heading.x);

        // A ray is a few lines nearly on top of each other, not a ribbon.
        float across2 = (hashed(index, 6.0) - 0.5) * 2.0 * (ray ? 0.08 : 1.0);
        float ahead = hashed(index, 9.0) * 0.4;

        // The beat opens the bundle out, which is the core answering it.
        // A swell draws it in; the beat and the drop pull it out of round,
        // along the way the bundle is leaving, so the core reads as being
        // stretched by what is leaving it rather than simply inflated.
        float wide = spark * (0.6 + 0.9 * pulse) * (1.0 - 0.7 * squeeze);

        vec2 placed = onOutline + sideways * (across2 * wide) +
                      heading * (ahead * wide + stretch * spark * 2.0);

        pos = from + vec2(placed.x / aspect, placed.y) * own;

        // Born while the ink is gathered, it is born where it belongs.
        // Born on the outline and left to find its own place, every new
        // bundle drew a line across the resting shape on its way there.
        if (!fromElsewhere) {
            pos = mix(pos, restingAt(index), clamp(settle, 0.0, 1.0));
        }

        // In screen widths a second. Short, because the drag has it back
        // within a quarter of a second: a beat is a dart out of the core,
        // not a flight across the paper.
        // A bundle leaving a secondary emitter is thrown harder than one
        // leaving the core, because it has one second to be seen going
        // somewhere and the core has the rest of the song.
        //
        // And hardly thrown at all while the ink is gathered: a bundle born
        // into the paused dot belongs in the dot, and one darting out of it
        // is a hair sticking out of what is meant to be a still point.
        float thrown = (0.06 + 0.9 * burst) * (fromElsewhere ? 1.5 : 1.0) *
                       (1.0 - 0.9 * clamp(settle, 0.0, 1.0));
        // And a ray goes far: it is the one thing in a drop that crosses
        // the paper, each of its lines at a slightly different speed, so it
        // leaves as one line and fans as it goes.
        if (ray) {
            thrown = (0.4 + 0.75 * burst) * (0.85 + 0.3 * hashed(index, 7.0)) *
                     (1.0 - clamp(settle, 0.0, 1.0));
        }

        vel = vec2(heading.x / aspect, heading.y) * thrown;
    } else {
        // Gone, and not coming back until its life runs out. A filament
        // that has drifted well off the sheet is not drawn and is not
        // worth carrying, and â€” this is the part that cost an afternoon â€”
        // it must not be put back at the core either. Putting it back is
        // what piles thousands of them on one spot with no speed at all
        // and draws a solid block there.
        if (dot(pos - core, pos - core) > kLost * kLost) {
            fragColor = vec4(kParked, 0.0, 0.0);
            return;
        }

        // Carried by the flow rather than pushed by it.
        //
        // A force added to a velocity every frame is a thing that
        // accelerates, and in a field that points much the same way across
        // the whole screen it accelerates in much the same direction for
        // as long as it lives. That is what turned the first attempt at
        // this into one diagonal smear: nothing bounded the speed.
        //
        // So the field is a velocity, not a force. A filament settles into
        // whatever the flow is doing where it is, over about a third of a
        // second, and a filament that was thrown spends that time losing
        // its throw. Nothing can run away.
        // Each bundle reads the field a little way along from the next, so
        // two ribbons leaving at the same moment do not trace one line.
        vec2 together = vec2(bundle * 0.013, bundle * -0.019) * clamp(coherence, 0.0, 1.0);

        // The field turns over on a clock of its own, and slowly. Sampling
        // it at how far the ink has travelled tied the two together, so a
        // loud passage both ran the ink faster and shook the field it was
        // running through, and a filament never got round a vortex because
        // the vortex had moved on. What curls has to hold still enough to
        // be curled around.
        // Held sound is drawn with a coarser field. A slow flow on its own
        // gives short strands, because a strand is how far a filament got
        // in the time its record covers -- so what makes a quiet passage
        // long and wavy rather than small and tight is making the turns of
        // the field bigger, not only making the ink slower.
        float fineness = noiseScale * (1.0 - 0.5 * gather);

        vec2 sweeping = curlAt(pos + together, drift, fineness);

        // And a second, finer turn of the same field on top of it, so a
        // strand kinks and wobbles along its length instead of tracing one
        // smooth arc. There is always some of it; the top of the sound
        // adds to it rather than being the whole of it.
        vec2 fine = curlAt(pos + vec2(13.0, 7.0), drift * 4.0, fineness * 5.0) *
                    (0.3 + 0.7 * detail) * 0.12;

        vec2 carried = (sweeping + fine) * (0.4 + 1.2 * turbulence) * flow * kFlowShare;

        // And ink spreads.
        //
        // A field made of curl alone only stirs. In two dimensions its
        // streamlines are the contours of one scalar, which are closed
        // loops: a filament goes round and round the vortex it was born in
        // and never leaves it, however fast it is driven and however long
        // it lives. That is a ball of thread, and no amount of tuning the
        // speed or the life or the size of the vortices turns a ball of
        // thread into a cloud. It was measured three ways before it was
        // believed.
        //
        // So there is a push outwards from the core as well, which is what
        // a drop of ink actually does in water. It is gentle, it answers
        // the music like everything else here, and it lets go once the ink
        // is well out, so the far strands drift on the flow instead of
        // marching off in straight lines.
        vec2 outward = pos - core;
        float far = length(outward * vec2(aspect, 1.0));

        // And the beat opens it out. This is what a beat does to ink that
        // is already drawn, which is the only thing anybody can see: a
        // handful of filaments are born on any one frame, so a beat that
        // only changed how they were born changed nothing anybody could
        // point at. It is a speed and not a shove, so the drag still has
        // the last word and nothing runs away.
        if (far > 1.0e-5) {
            vec2 going = (outward / far) * flow * kSpreadShare *
                         (1.0 + 3.0 * clamp(burst, 0.0, 1.0)) *
                         (1.0 - smoothstep(0.3, 0.9, far));

            going.x /= aspect;
            carried += going;
        }

        // In the screen's shape going in, so back out of it coming out:
        // what moves a filament is where it is on screen, not where it is
        // in the numbers.
        carried.x /= aspect;

        // None of which is wanted once the ink has been gathered. The flow
        // and the spreading both carry a filament away from where the dot
        // wants it, and left running underneath they are what kept the
        // gathered ink fraying outwards into a hairy ring.
        carried *= 1.0 - clamp(settle, 0.0, 1.0);

        // A ray keeps its throw: hardly any drag and hardly any flow, so
        // it runs out straight and slows rather than curling up.
        if (ray) {
            vel = mix(carried * 0.25, vel, exp(-1.4 * dt));
        } else {
            vel = mix(carried, vel, exp(-kSettlesPerSecond * dt));
        }

        // Held sound draws the ink slowly home. Not the gathering below,
        // which is where it goes when the music stops: this is a drift
        // towards the core while a pad is playing, so a soft passage reads
        // as the ink collecting rather than as the ink carrying on more
        // quietly.
        if (gather > 0.0) {
            vec2 home = core - pos;
            float away2 = length(home * vec2(aspect, 1.0));

            if (away2 > 1.0e-4) {
                vel += (home / away2) * gather * flow * 0.006;
            }
        }

        // And drawn home while the ink is gathering, into a small dot that
        // breathes.
        //
        // Each filament has a place of its own inside the dot rather than
        // all of them being pulled to one distance from the core. Pulled to
        // a distance, they made a shell: everything inside it was pushed
        // back out to it, and what a paused song left on the screen was a
        // hollow, hairy ring. Spread evenly over a disc, they fill it.
        if (settle > 0.0) {
            float gathered = clamp(settle, 0.0, 1.0);

            vec2 place = restingAt(index);

            // Gathered onto the strands, a filament is held on its place
            // rather than chasing it. Chasing, it trails a few pixels
            // behind, and the half running up trails the other way from the
            // half running down, which left a step in each strand where the
            // two met. Held only once it is nearly there, so ink still on
            // its way in arrives by flowing rather than by jumping.
            //
            // And one that has just run off the end of its strand starts
            // again before the core at once: drawn back it would leave a
            // line all the way down the strand. Only that one -- told by
            // its place having just come round to the start -- and not ink
            // that is merely still some way off.
            if (strands) {
                float off = length((place - pos) * vec2(aspect, 1.0));
                bool wrapped = gathered > 0.97 && strandAlong(index) < 0.03 && off > 0.12;
                float held = wrapped ? 1.0
                                     : smoothstep(0.85, 1.0, gathered) * (1.0 - smoothstep(0.02, 0.06, off));
                pos = mix(pos, place, held);
                vel *= 1.0 - held;
            }

            // Towards it, faster as the gathering completes, and never
            // faster than a screen in a little over a second, so ink far out
            // comes home as a drawing-in rather than a snap.
            vec2 pull = (place - pos) * (1.5 + 6.0 * gathered);
            float speed = length(pull * vec2(aspect, 1.0));

            if (speed > 0.8) {
                pull *= 0.8 / speed;
            }

            vel = mix(vel, pull, 1.0 - exp(-10.0 * gathered * dt));
        }

        pos += vel * dt;
    }

    // And anything that has stopped being a number at all is parked.
    //
    // A float texture keeps whatever it is given, and a not-a-number
    // spreads to everything it is mixed with and never washes out. Written
    // as a test that fails rather than one that passes, because nothing
    // compares true to not-a-number; the large bound catches an infinity
    // the same way.
    //
    // Parked rather than put back at the core, for the reason above: the
    // core is the one place a filament must never be sent to wait.
    if (!(dot(pos, pos) < 1.0e18) || !(dot(vel, vel) < 1.0e18)) {
        pos = kParked;
        vel = vec2(0.0);
    }

    fragColor = vec4(pos, vel);
}
