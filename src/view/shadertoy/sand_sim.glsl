// Cymatic sand: the sand itself. Buffer A of the Cymatic Sand theme.
//
// Written for this application. The idea is the old one of Ernst Chladni's:
// a plate is made to ring, sand is scattered on it, and the sand is thrown
// off everywhere the plate moves and comes to rest along the lines where it
// does not -- the nodal lines -- drawing the shape of the note.
//
// What makes it follow the music:
//
// - A song is not one note, and a plate driven by many rings in many of its
//   shapes at once, added together. So the plate here rings four, from a
//   broad one to a fine one, each as hard as its own part of the spectrum
//   -- bass, low mids, mids, treble -- is above its usual: a kick swells
//   the broad figure, a hi-hat the fine lattice, and the lines move with
//   the beat. Shapes ordered by how many half-waves they have, and several
//   added for a chord, as rafiatasafi's Chladni tuner does.
// - Sand only leaves the plate when the plate accelerates harder than
//   gravity; below that it rolls instead, towards the crests, not the
//   lines (van Gerner et al., "Inversion of Chladni patterns by tuning the
//   vibrational acceleration", Phys. Rev. E 82, 2010). So in a quiet bar
//   the figure slowly fills in and blurs, and each hit throws the sand
//   back onto the lines: it breathes with the rhythm.
// - A kick throws it up; a new set of shapes comes in every sixteen kicks.
//
// How the grains are moved -- down the slope of the plate's shape towards
// the lines, with a random jolt that is largest where the plate moves most
// -- is the technique of the Chladni demo in Alexandru Dan's GPU particle
// gallery (MIT); choosing the shape from the sound, Niko Dellic's Wavefield
// (MIT). Both are credited in THIRD_PARTY_NOTICES.md. No code from any of
// them.
//
// The sand is not a list of grains but how much sand there is at every
// texel, and every texel sends all of its sand somewhere each frame. What
// arrives is gathered from the texels round about, split between the four
// a grain lands among, so no sand is made and none is lost. Each texel
// works out its own way down the plate once and keeps it, so a texel
// gathering from its neighbours reads theirs from last frame instead of
// working out all of theirs again.
//
// iChannel0 is the sound; iChannel1 is this buffer as it was last frame.
//
//   r: sand at this texel, where an average plate holds one
//   g, b: which way its sand goes down the plate, and how far, in texels
//   a: how hard the plate moves here, from nothing on a line up
//
// Three texels in the corner keep the plate's state:
//   0: how loud each of the four parts of the spectrum is now
//   1: how loud each usually is
//   2: r the set of shapes, g kicks counted, b the kick last frame,
//      a seconds since the set changed

const float PI = 3.14159265;

// How far a grain can go in a frame, in texels. The gathering looks this
// far round, so this is what decides how much work each texel does.
const int REACH = 2;

// The notes the plate can ring: pairs of how many half-waves there are
// across it and down it. Low pairs are a few broad lines, high ones a fine
// lattice. Ordered roughly from the one to the other, so that a brighter
// sound -- more treble in it -- picks a finer figure.
const int MODES = 14;
vec3 modeAt(int i) {
    // The third number is which of a square plate's two families the
    // figure is from: -1 is symmetric across the diagonals, and always has
    // them among its lines; +1 is the other kind, which never does.
    if (i == 0) return vec3(1.0, 2.0, 1.0);
    if (i == 1) return vec3(1.0, 3.0, -1.0);
    if (i == 2) return vec3(2.0, 3.0, 1.0);
    if (i == 3) return vec3(1.0, 4.0, 1.0);
    if (i == 4) return vec3(2.0, 5.0, -1.0);
    if (i == 5) return vec3(3.0, 4.0, 1.0);
    if (i == 6) return vec3(3.0, 5.0, -1.0);
    if (i == 7) return vec3(1.0, 6.0, 1.0);
    if (i == 8) return vec3(4.0, 5.0, -1.0);
    if (i == 9) return vec3(2.0, 7.0, 1.0);
    if (i == 10) return vec3(3.0, 7.0, -1.0);
    if (i == 11) return vec3(5.0, 6.0, 1.0);
    if (i == 12) return vec3(4.0, 7.0, 1.0);
    return vec3(5.0, 8.0, -1.0);
}

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

vec2 hash22(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.xx + p3.yz) * p3.zy);
}

bool isState(ivec2 at) {
    return at.y == 0 && at.x < 3;
}

// Where a texel is on the plate: the middle of the screen at nought, the
// screen's height one across, so a figure is as round on a wide screen as
// on a square one.
vec2 plateAt(vec2 texel) {
    return (texel + 0.5 - 0.5 * iResolution.xy) / iResolution.y * 1.15;
}

// The plate's shape and its slope, for a note of n by m. The two halves
// taken away from each other are what makes a square plate's figures
// symmetric across its diagonals; the slope is worked out exactly rather
// than measured, since every texel needs it for every texel round it.
vec3 plate(vec2 p, vec2 nm, float family) {
    float n = nm.x * PI;
    float m = nm.y * PI;
    float cnx = cos(n * p.x), snx = sin(n * p.x);
    float cmy = cos(m * p.y), smy = sin(m * p.y);
    float cmx = cos(m * p.x), smx = sin(m * p.x);
    float cny = cos(n * p.y), sny = sin(n * p.y);

    float a = cnx * cmy + family * cmx * cny;
    float dx = -n * snx * cmy - family * m * smx * cny;
    float dy = -m * cnx * smy - family * n * cmx * sny;
    return vec3(a, dx, dy);
}

// The four parts of the spectrum the shapes answer, as where they start
// and end along it (the spectrum runs to half the sample rate, 24 kHz):
// bass to 150 Hz, low mids to 600, mids to 2.5 kHz, treble to 10 kHz.
float band(int k) {
    vec2 span = k == 0 ? vec2(0.0017, 0.0063)
              : k == 1 ? vec2(0.0063, 0.025)
              : k == 2 ? vec2(0.025, 0.104)
              : vec2(0.104, 0.42);
    float sum = 0.0;
    for (int i = 0; i < 8; i++) {
        float x = mix(span.x, span.y, (float(i) + 0.5) / 8.0);
        sum += texture(iChannel0, vec2(x, 0.25)).x;
    }
    return sum / 8.0;
}

// The four shapes of a set, from broad to fine.
vec3 shapeOf(float set, int k) {
    return modeAt(int(min(set + float(k) * 3.0, float(MODES - 1))));
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    ivec2 at = ivec2(fragCoord);
    ivec2 size = ivec2(iResolution.xy);
    bool fresh = iFrame < 2;

    vec4 level = texelFetch(iChannel1, ivec2(0, 0), 0);
    vec4 usual = texelFetch(iChannel1, ivec2(1, 0), 0);
    vec4 show = texelFetch(iChannel1, ivec2(2, 0), 0);

    float kick = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) kick = lw_drums.w;
    float snare = lw_drums.y;

    float dt = clamp(iTimeDelta, 0.0, 0.05);

    // ---- The plate's state ------------------------------------------------
    if (isState(at)) {
        if (fresh) {
            fragColor = at.x == 2 ? vec4(1.0, 0.0, 0.0, 0.0) : vec4(0.3);
            return;
        }
        vec4 now = vec4(band(0), band(1), band(2), band(3));
        if (at.x == 0) {
            // At once on the way up, a fifth of a second to fall back: a
            // hit is seen the frame it lands and lingers long enough to
            // move the sand.
            vec4 fall = level * exp(-dt / 0.2);
            fragColor = max(now, fall);
        } else if (at.x == 1) {
            fragColor = mix(usual, now, 1.0 - exp(-dt / 3.0));
        } else {
            float set = show.r;
            float kicks = show.g;
            float since = show.a + dt;
            bool kicked = kick > 0.25 && kick - show.b > 0.12;
            if (kicked) {
                kicks += 1.0;
            }
            // A new set of shapes every sixteen kicks, or after half a
            // minute without them.
            if ((kicked && kicks >= 16.0) || since > 30.0) {
                set = mod(set + 1.0 + floor(hash12(vec2(iTime, kicks)) * 3.0), 5.0);
                kicks = 0.0;
                since = 0.0;
            }
            fragColor = vec4(set, kicks, kick, since);
        }
        return;
    }

    // ---- The sand ----------------------------------------------------------
    if (fresh) {
        // Scattered evenly, as if poured.
        fragColor = vec4(0.55 + 0.9 * hash12(fragCoord * 1.37), 0.0, 0.0, 0.0);
        return;
    }

    // How hard each shape rings: as far as its part of the sound is above
    // its usual, and a little always, so a held note still draws.
    vec4 weight = clamp(vec4(0.12) + (level - usual) * 5.0, vec4(0.03), vec4(1.0));
    // How hard the plate is driven: by how far the sound has jumped above
    // its usual in all four parts, by the snare, and hardest by a kick.
    vec4 rise = max(level - usual, vec4(0.0));
    float accel = (rise.x * 1.5 + rise.y + rise.z + rise.w * 0.7) * 6.0 + 0.6 * snare + 1.2 * kick * kick;

    // This texel's own way down the plate, kept for next frame.
    vec2 here = plateAt(vec2(at));
    float a = 0.0;
    vec2 slope = vec2(0.0);
    float finest = 1.0;
    for (int k = 0; k < 4; k++) {
        vec3 mode = shapeOf(show.r, k);
        vec3 s = plate(here, mode.xy, mode.z);
        float w = weight[k];
        a += w * s.x;
        // Each shape's slope as steep for a fine one as for a broad one.
        slope += w * s.yz / (PI * max(mode.x, mode.y));
        finest = max(finest, w);
    }
    a /= finest;
    slope /= finest;
    // Over gravity, down the slope of the shaking to the lines; under it,
    // rolling slowly the other way, up onto the crests.
    float thrown = smoothstep(0.25, 0.6, accel);
    vec2 way = -sign(a) * slope * mix(-0.12, 0.9 * min(accel, 2.0), thrown);
    float most = float(REACH) - 0.05;
    if (length(way) > most) way *= most / length(way);

    float gathered = 0.0;
    for (int y = -REACH; y <= REACH; y++) {
        for (int x = -REACH; x <= REACH; x++) {
            ivec2 from = at + ivec2(x, y);
            if (from.x < 0 || from.y < 0 || from.x >= size.x || from.y >= size.y) continue;
            if (isState(from)) continue;

            vec4 there = texelFetch(iChannel1, from, 0);
            float sand = there.r;
            if (sand <= 0.0) continue;

            vec2 texel = vec2(from);
            vec2 move = there.gb;

            // Thrown about where the plate is moving, by how hard it is:
            // hardly at all on a line, a lot on a crest, most on a kick.
            vec2 r = hash22(texel + vec2(float(iFrame) * 7.13, float(iFrame) * 3.71));
            float angle = r.x * 2.0 * PI;
            float amount = (there.a * 0.9 + 0.12) * (0.15 + accel) * 0.45 * thrown + 0.04;
            move += vec2(cos(angle), sin(angle)) * amount * sqrt(r.y);

            float far = length(move);
            if (far > most) move *= most / far;

            vec2 land = clamp(texel + move, vec2(0.0), vec2(size) - 1.0);
            vec2 off = abs(land - vec2(at));
            float share = max(0.0, 1.0 - off.x) * max(0.0, 1.0 - off.y);
            gathered += sand * share;
        }
    }

    fragColor = vec4(gathered, way, clamp(abs(a), 0.0, 1.0));
}
