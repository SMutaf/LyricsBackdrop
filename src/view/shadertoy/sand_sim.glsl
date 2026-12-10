// Cymatic sand: the sand itself. Buffer A of the Cymatic Sand theme.
//
// Written for this application. The idea is the old one of Ernst Chladni's:
// a plate is made to ring, sand is scattered on it, and the sand is thrown
// off everywhere the plate moves and comes to rest along the lines where it
// does not -- the nodal lines -- drawing the shape of the note. How the
// grains are moved here (down the slope of the plate's shape towards the
// lines, with a random jolt that is largest where the plate moves most) is
// the technique of the Chladni demo in Alexandru Dan's GPU particle gallery,
// and choosing the shape from how bright the sound is comes from Niko
// Dellic's Wavefield; both are credited in THIRD_PARTY_NOTICES.md. Neither's
// code is here.
//
// The sand is not a list of grains but how much sand there is at every
// texel, and every texel sends all of its sand somewhere each frame: down
// the slope, plus its jolt. What arrives is gathered from the texels round
// about, split between the four a grain lands among, so no sand is made and
// none is lost -- it can only pile up, which is what draws the lines.
//
// iChannel0 is the sound; iChannel1 is this buffer as it was last frame.
// Two texels in the corner keep the plate's state: which note it is
// ringing, how it is changing, and how loud.
//
//   r: sand at this texel, where an average plate holds one
//   a: one once the plate has been set up; nothing the first frame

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
    return at.y == 0 && at.x < 2;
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

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    ivec2 at = ivec2(fragCoord);
    ivec2 size = ivec2(iResolution.xy);

    vec4 state = texelFetch(iChannel1, ivec2(0, 0), 0);
    vec4 more = texelFetch(iChannel1, ivec2(1, 0), 0);
    bool fresh = state.a < 0.5;

    // What the music is doing. The spectrum's brightness -- where in it
    // the weight of the sound sits -- picks the figure; how loud it is
    // shakes the plate; a kick throws the sand up.
    float kick = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) kick = lw_drums.w;
    float snare = lw_drums.y;

    float dt = clamp(iTimeDelta, 0.0, 0.05);

    // ---- The plate's state, kept in two texels in the corner ----------
    if (isState(at)) {
        float total = 0.0;
        float weighted = 0.0;
        for (int i = 0; i < 64; i++) {
            float x = (float(i) + 0.5) / 64.0;
            // Low notes are most of a song's energy; reading the spectrum
            // squared makes room for the rest.
            float v = texture(iChannel0, vec2(x * x * 0.7, 0.25)).x;
            total += v;
            weighted += v * x;
        }
        float loudness = total / 64.0;
        float brightness = total > 0.001 ? weighted / total : 0.0;

        // r, g: the note ringing now, which slides towards the one wanted;
        // b: how bright the sound has been, smoothed; a: set up.
        // more.r: how long since the figure last changed; more.g: which of
        // the notes is wanted; more.b: how loud, smoothed; more.a: which
        // family, gliding between the two like the note does.
        if (fresh) {
            if (at.x == 0) fragColor = vec4(modeAt(4).xy, 0.3, 1.0);
            else fragColor = vec4(0.0, 4.0, 0.0, modeAt(4).z);
            return;
        }

        float bright = mix(state.b, brightness, 1.0 - exp(-dt * 1.5));
        float loud = mix(more.b, loudness, 1.0 - exp(-dt * 6.0));
        float held = more.r + dt;
        float wanted = more.g;

        // A new figure on a kick, once the last has had time to form --
        // or after a long while with no kick at all -- chosen by how bright
        // the sound is, with a little chance in it so the same song does
        // not draw the same figure every time round.
        bool change = (held > 5.0 && kick > 0.55) || held > 14.0;
        if (change) {
            float pick = clamp(bright * 2.4, 0.0, 1.0) * float(MODES - 1);
            float next = floor(pick + (hash12(vec2(iTime, held)) - 0.5) * 4.0 + 0.5);
            next = clamp(next, 0.0, float(MODES - 1));
            if (abs(next - wanted) < 0.5) next = mod(next + 1.0 + floor(hash12(vec2(held, iTime)) * 3.0), float(MODES));
            wanted = next;
            held = 0.0;
        }

        if (at.x == 0) {
            // The note glides rather than jumps: on the way, the plate
            // rings something in between, and the sand flows from one
            // figure into the next instead of being wiped.
            vec2 target = modeAt(int(wanted)).xy;
            vec2 nm = state.rg + (target - state.rg) * (1.0 - exp(-dt * 0.9));
            fragColor = vec4(nm, bright, 1.0);
        } else {
            float family = modeAt(int(wanted)).z;
            float glided = more.a + (family - more.a) * (1.0 - exp(-dt * 0.9));
            fragColor = vec4(held, wanted, loud, glided);
        }
        return;
    }

    // ---- The sand ------------------------------------------------------
    if (fresh) {
        // Scattered evenly, as if poured.
        fragColor = vec4(0.55 + 0.9 * hash12(fragCoord * 1.37), 0.0, 0.0, 1.0);
        return;
    }

    vec2 nm = state.rg;
    float loud = more.b;

    // How hard the plate is being driven: some always, so the sand settles
    // even in a quiet passage; more with the music; most on a kick.
    float drive = 0.35 + 1.6 * loud + 0.4 * snare;
    float jolt = 1.4 * kick * kick;

    float gathered = 0.0;
    for (int y = -REACH; y <= REACH; y++) {
        for (int x = -REACH; x <= REACH; x++) {
            ivec2 from = at + ivec2(x, y);
            if (from.x < 0 || from.y < 0 || from.x >= size.x || from.y >= size.y) continue;
            if (isState(from)) continue;

            float sand = texelFetch(iChannel1, from, 0).r;
            if (sand <= 0.0) continue;

            vec2 texel = vec2(from);
            vec3 shape = plate(plateAt(texel), nm, more.a);

            // Down the slope of |shape|, towards where the plate is still,
            // as fast for a broad figure as for a fine one.
            vec2 slope = sign(shape.x) * shape.yz / (PI * max(nm.x, nm.y));
            vec2 move = -slope * 0.7 * drive;

            // And thrown about where the plate is moving: hardly at all on
            // a nodal line, a lot on the crest between two.
            vec2 r = hash22(texel + vec2(float(iFrame) * 7.13, float(iFrame) * 3.71));
            float angle = r.x * 2.0 * PI;
            float amount = (abs(shape.x) * 0.9 + 0.22) * drive * 0.55 + jolt * (0.3 + abs(shape.x));
            move += vec2(cos(angle), sin(angle)) * amount * sqrt(r.y);

            float far = length(move);
            float most = float(REACH) - 0.05;
            if (far > most) move *= most / far;

            // Where it lands, kept on the plate, and how much of it lands
            // here: the share of the four texels round where it landed.
            vec2 land = clamp(texel + move, vec2(0.0), vec2(size) - 1.0);
            vec2 off = abs(land - vec2(at));
            float share = max(0.0, 1.0 - off.x) * max(0.0, 1.0 - off.y);
            gathered += sand * share;
        }
    }

    fragColor = vec4(gathered, 0.0, 0.0, 1.0);
}
