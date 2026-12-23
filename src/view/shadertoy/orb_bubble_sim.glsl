// Orb, Bubble: Buffer A. What the song is doing, how the bubble trembles, the
// small ones it throws off, and the colours a soap film has.
//
// Written for this application, GPL as the rest of it. Nothing here is a
// picture; it is numbers, in the corner of the buffer:
//
//   rows 0 to 8   the song: see orb_song.glsl
//   row 9         texels 0 to 4: the bubble's trembling, in two lobes round it,
//                 three, four, five and six:  x how far out they stand,
//                 y how fast they move
//   rows 10, 11   ten small bubbles.  Where it is, in x and y, in radii of the
//                 big one; z how big; w how old in seconds, or below nought
//                 for one that is not there. And under it x, y how fast it goes,
//                 z a number of its own, w how long it lasts
//   rows 12 to 19 the colour of a soap film for every length light goes
//                 further by passing through it, nought to a thousandth of a
//                 millimetre, in 128 steps
//
// A soap bubble rings when it is struck, each number of lobes at a pitch of its
// own and the more of them the faster, and that is what is done here: the lobes
// are springs, held out by their own part of the spectrum, the two by the bass
// and the six by the air, and struck by the drums. A kick strikes the slow ones
// and throws off two small bubbles, a snare the quick ones and one.

#define SONG_FROM iChannel1
#define SONG_ROW 0
#include "orb_song.glsl"
#include "orb_song_sim.glsl"

vec3 hash31(float p) {
    vec3 q = fract(vec3(p) * vec3(0.1031, 0.1030, 0.0973));
    q += dot(q, q.yzx + 33.33);
    return fract((q.xxy + q.yzz) * q.zyx);
}

// Light that has gone so many nanometres further in the film than light
// thrown back off its front, met with it again: some colours are doubled and
// some put out. Summed over the spectrum as the eye's three sorts of cone see it.
vec3 filmColour(float further) {
    vec3 sum = vec3(0.0);
    vec3 whole = vec3(0.0);
    for (int i = 0; i < 24; ++i) {
        float wave = 395.0 + float(i) * 13.0;
        float met = sin(6.28318 * 1.33 * further / wave);
        vec3 cones = vec3(exp(-pow((wave - 605.0) / 42.0, 2.0)) + 0.28 * exp(-pow((wave - 442.0) / 22.0, 2.0)),
                          exp(-pow((wave - 545.0) / 40.0, 2.0)),
                          exp(-pow((wave - 455.0) / 28.0, 2.0)));
        sum += cones * met * met;
        whole += cones;
    }
    return sum / whole;
}

vec4 lobes(int which, float dt, bool fresh) {
    if (fresh) return vec4(0.0);
    vec4 kept = texelFetch(iChannel1, ivec2(which, 9), 0);
    float f = float(which);

    float place = f / 4.0;
    float heard = which == 0 ? songTexel(3, 0).x
                : which == 4 ? songTexel(3, 0).w
                             : 0.5 * (barAt(place - 0.06) + barAt(place + 0.06));
    float held = heard * mix(0.062, 0.020, place);
    float pitch = 13.0 + 7.5 * f;
    float speed = kept.y;
    float out_ = kept.x;

    if (songKicks()) speed += (which == 0 ? 0.72 : which == 1 ? -0.60 : which == 2 ? 0.34 : 0.0) * (0.6 + 0.4 * songDrum());
    if (songSnares()) speed += which == 2 ? -0.55 : which == 3 ? 0.62 : which == 4 ? 0.60 : 0.0;

    for (int i = 0; i < 4; ++i) {
        float h = dt / 4.0;
        speed += (pitch * pitch * (held - out_) - 0.22 * pitch * speed) * h;
        out_ += speed * h;
    }
    return vec4(clamp(out_, -0.11, 0.11), clamp(speed, -8.0, 8.0), 0.0, 0.0);
}

vec4 small(int which, bool where, float dt, bool fresh) {
    if (fresh) return where ? vec4(0.0, 0.0, 0.0, -1.0) : vec4(0.0);

    vec4 at = texelFetch(iChannel1, ivec2(which, 10), 0);
    vec4 way = texelFetch(iChannel1, ivec2(which, 11), 0);

    // The first eight are the kicks', two at a time, the last two the snares'.
    vec4 counts = songTexel(4, 0);
    bool kicks = which < 8;
    float round_ = kicks ? counts.x : counts.y;
    bool turn = kicks ? int(mod(round_, 4.0)) == which / 2 : int(mod(round_, 2.0)) == which - 8;
    bool born = turn && (kicks ? songKicks() : songSnares());

    if (born) {
        vec3 h = hash31(round_ * 3.7 + float(which) * 17.3 + 1.0);
        vec3 g = hash31(round_ * 5.1 + float(which) * 9.7 + 40.0);
        // The two of a kick go to either side, and rather up than down.
        float side = kicks ? ((which & 1) == 0 ? 0.0 : 3.14159) : 0.0;
        float turn_ = side + (h.x - 0.5) * 2.3 + 0.25;
        vec2 out_ = normalize(vec2(cos(turn_), sin(turn_) + 0.25));
        float size = mix(0.030, 0.105, h.y * h.y) * (0.75 + 0.45 * songTexel(0, 0).y);
        if (where) return vec4(out_ * 0.98, size, 0.0);
        return vec4(out_ * mix(1.15, 2.05, h.z) * (1.15 - 3.0 * size), g.x, mix(1.1, 2.1, g.y));
    }

    if (at.w < 0.0) return where ? at : way;
    float age = at.w + dt;
    if (!where) {
        // The air stops it, and it rises.
        vec2 slowed = way.xy * exp(-dt * 3.4);
        slowed.y += dt * 0.42;
        return vec4(slowed, way.zw);
    }
    if (age > way.w) return vec4(0.0, 0.0, 0.0, -1.0);
    vec2 to = at.xy + way.xy * dt + vec2(sin(age * 3.1 + way.z * 20.0), 0.0) * 0.10 * dt;
    return vec4(to, at.z, age);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    float dt = songTime();
    bool fresh = songFresh();
    if (songStep(fragCoord, dt, fresh, fragColor)) return;

    ivec2 at = ivec2(fragCoord);
    fragColor = vec4(0.0);
    if (at.x >= SONG_WIDE || at.y > 19) return;
    if (at.y == 9) {
        if (at.x < 5) fragColor = lobes(at.x, dt, fresh);
    } else if (at.y < 12) {
        if (at.x < 10) fragColor = small(at.x, at.y == 10, dt, fresh);
    } else {
        fragColor = vec4(filmColour(float(at.x + (at.y - 12) * SONG_WIDE) * 1000.0 / 127.0), 1.0);
    }
}
