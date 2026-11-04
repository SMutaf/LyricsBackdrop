#version 440

// One step of the ink.
//
// Every filament is one texel of a float texture holding where it is and
// how fast it is going. This pass reads the texture it was in last frame
// and writes where everything has got to, into the other one; next frame
// the two swap over. Nothing here starts from a resting place — a filament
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
    // how many texels a row of the state holds.
    float life;
    float across;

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

// How much of a screen a filament crosses in a second at the flow it was
// given, and how quickly it gives up a throw and joins the flow.
const float kFlowShare = 0.1;
const float kSettlesPerSecond = 3.0;

// Where a filament waits when it is not in use. Far enough off the sheet
// that nothing draws it and nothing has to be told not to.
const vec2 kParked = vec2(-10.0, -10.0);

// And how far from the core counts as gone. Well past the corners of any
// sheet, so nothing still worth drawing is ever given up on.
const float kLost = 3.0;

void main() {
    vec4 was = texture(wasAt, v_at);

    vec2 pos = was.xy;
    vec2 vel = was.zw;

    // Which filament this texel holds, and the numbers that are its own
    // for as long as it exists.
    float index = floor(v_at.y * across) * across + floor(v_at.x * across);
    float offset = hashed(index, 1.0);
    float spin = hashed(index, 2.0);

    // Not all of them are alive. Turning the rate down leaves the rest
    // parked, which is how the ink is thinned without drawing fewer
    // filaments badly.
    //
    // Parked well off the sheet rather than at the core. Whoever draws
    // these does not get to be told which ones are parked — it reads a
    // texel, and which filament a texel holds is a thing the two of us
    // have to agree about, which is exactly the sort of agreement that
    // breaks quietly. Out here nothing has to agree: a filament off the
    // sheet is not drawn because it is off the sheet.
    if (hashed(index, 3.0) > emission) {
        fragColor = vec4(kParked, 0.0, 0.0);
        return;
    }

    // Which stream of a burst it belongs to.
    //
    // A stream is reborn all at once, not filament by filament. That is
    // the difference between ink and haze: a few thousand filaments
    // released together from the same place in the same direction travel
    // as one sheet and curl as one sheet, which is what a veil is. Released
    // a few at a time they are a drizzle, and a drizzle of trails is a grey
    // wash however it is tuned.
    //
    // So how long a filament lives and when it is born belong to its
    // stream rather than to itself, with a hair of its own on top so the
    // leading edge of a sheet is an edge and not a ruled line.
    float streams = 12.0;
    float stream = floor(hashed(index, 4.0) * streams);

    float ownLife = life * (0.7 + 0.6 * hashed(stream, 5.0));
    float born0 = hashed(stream, 1.0) + 0.03 * offset;

    float now = (travelled + born0 * ownLife) / ownLife;
    float before = (travelled - flow * dt + born0 * ownLife) / ownLife;

    bool born = floor(now) != floor(before) || was == vec4(0.0);

    if (born) {
        // The direction the whole stream is leaving in, and this
        // filament's own, mixed by how coherent a burst was asked to be.
        float ofTheStream = hashedPair(stream, floor(now)) * 6.2831853;
        float ofItsOwn = spin * 6.2831853;

        float turn = mix(ofItsOwn, ofTheStream, clamp(coherence, 0.0, 1.0));

        // Over a small disc rather than a ring, so the sheet that leaves
        // has a thickness to it.
        float away = spark * sqrt(hashed(index, 6.0));
        float round = hashed(index, 9.0) * 6.2831853;

        pos = core + vec2(cos(round) * away / aspect, sin(round) * away);

        // In screen widths a second, so a burst crosses a good part of
        // the screen before the flow takes it over.
        float thrown = 0.12 + 1.8 * burst;
        vel = vec2(cos(turn) / aspect, sin(turn)) * thrown;
    } else {
        // Gone, and not coming back until its life runs out. A filament
        // that has drifted well off the sheet is not drawn and is not
        // worth carrying, and — this is the part that cost an afternoon —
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
        vec2 together = vec2(stream * 0.011, stream * -0.017) * clamp(coherence, 0.0, 1.0);

        vec2 sweeping = curlAt(pos + together, travelled * 0.2, noiseScale);
        vec2 fine = curlAt(pos + vec2(13.0, 7.0), travelled * 0.75, noiseScale * 5.0) *
                    detail * 0.25;

        vec2 carried = (sweeping + fine) * (0.4 + 1.2 * turbulence) * flow * kFlowShare;

        // In the screen's shape going in, so back out of it coming out:
        // what moves a filament is where it is on screen, not where it is
        // in the numbers.
        carried.x /= aspect;

        vel = mix(carried, vel, exp(-kSettlesPerSecond * dt));

        // And pulled home while the ink is gathering, harder the further
        // out it is, so the whole thing draws itself into a cluster rather
        // than stopping where it stands.
        if (settle > 0.0) {
            vec2 home = core - pos;
            vec2 pull = home * (0.9 + 3.0 * settle);

            // Once it is in, the cluster breathes rather than sitting
            // perfectly still.
            float turn = 6.2831853 * (breath + hashed(index, 8.0));
            vec2 stirred = vec2(cos(turn) / aspect, sin(turn)) * 0.02 * settle;

            vel = mix(vel, pull + stirred, clamp(settle * 0.7, 0.0, 1.0));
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
