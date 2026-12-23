// Orb, Glass: Buffer A. What the song is doing, and the light inside the ball.
//
// Written for this application, GPL as the rest of it. The look is that of the
// dark glass ball the phone assistants of 2026 are drawn as; no code from any
// of them.
//
// Four folded sheets of light stand in the glass, one for each quarter of the
// spectrum, and each is a graph of its quarter: how high it stands is how loud
// that part of the song is, and along it, from the middle out, are its sixteen
// bars, so a note is a peak that runs through the ball. A kick goes out from the
// middle through all four as a ring.
//
// The light is added up along the way a look takes through the glass. From one
// step to the next a sheet is taken to be straight, and what its light comes to
// between them is worked out rather than sampled, so sixteen steps show an edge
// as thin and as clean as hundreds would.
//
// The first nine rows, sixteen texels of each, are the song's -- see
// orb_song.glsl -- and lie outside the ball.

#define SONG_FROM iChannel1
#define SONG_ROW 0
#include "orb_song.glsl"
#include "orb_song_sim.glsl"

const float BALL = 0.64;
const int STEPS = 16;

float gClock;
float gRing;
float gStruck;
vec4 gLoud;

// How high a sheet stands at a place in the ball.
float sheetAt(int which, vec3 q) {
    float f = float(which);
    float far = dot(q.xz, q.xz);
    float loud = gLoud[which];

    float swing = sin(q.x * 3.1 + f * 1.7 + gClock * 1.9) * 0.62
                + sin(q.x * 5.3 - q.z * 2.4 + f * 2.6 - gClock * 1.3) * 0.30
                + sin(q.z * 3.7 + f - gClock * 0.9) * 0.34;

    // Its own bars, the lowest in the middle, up on one sheet and down on the
    // next so that they do not hide one another.
    float bars = barAt((f + 0.02 + 0.94 * min(abs(q.x) * 1.12, 1.0)) * 0.25);
    float up = (which & 1) == 0 ? 1.0 : -0.8;

    float ring = (sqrt(far) - gRing) / 0.20;
    // Set a little apart, so that at rest they are four and not one.
    float set = which == 0 ? 0.15 : which == 1 ? -0.10 : which == 2 ? 0.03 : -0.22;
    float high = set + swing * (0.085 + 0.25 * loud) + up * bars * bars * 0.44 + gStruck * exp(-ring * ring);
    return high * (1.0 - 0.60 * far);
}

// The light of an edge summed from below it up to a height, and of the glow
// that hangs under it.
float edgeUpTo(float y, float thin) {
    return y * thin / (abs(y) + thin);
}

float glowUpTo(float y, float falls) {
    return y < 0.0 ? exp(y * falls) / falls : 1.0 / falls;
}

vec3 lightIn(vec2 b, float swell, float kick) {
    float z = sqrt(max(1.0 - dot(b, b), 0.0));
    vec3 n = vec3(b, z);
    vec3 way = refract(vec3(0.0, 0.0, -1.0), n, 1.0 / 1.43);
    float whole = 2.0 * dot(-n, way);
    float part = whole / float(STEPS);

    float c = cos(0.55);
    float s = sin(0.55);
    vec3 sum = vec3(0.0);
    vec4 last = vec4(0.0);

    for (int i = 0; i <= STEPS; ++i) {
        vec3 q = n + way * part * float(i);
        q.xz = vec2(c * q.x + s * q.z, c * q.z - s * q.x);

        vec4 above;
        for (int k = 0; k < 4; ++k) {
            // Each leans a little more than the one before.
            float lean = -0.16 + 0.10 * float(k);
            vec3 r = vec3(q.x + lean * q.y, q.y - lean * q.x, q.z);
            above[k] = r.y - sheetAt(k, r);
        }
        if (i > 0) {
            float inside = smoothstep(1.0, 0.70, length(q));
            float runs = 0.65 + 0.35 * sin(q.x * 9.0 + q.z * 7.0 + gClock * 2.4);
            for (int k = 0; k < 4; ++k) {
                float thin = 0.010 + 0.004 * float(k);
                float falls = 7.4 - 2.4 * gLoud[k];
                float from = last[k];
                float to = abs(above[k] - from) < 1e-3 ? from + 1e-3 : above[k];
                float edge = (edgeUpTo(to, thin) - edgeUpTo(from, thin)) / (to - from);
                float hang = (glowUpTo(to, falls) - glowUpTo(from, falls)) / (to - from);

                vec3 colour = k == 0   ? vec3(0.08, 0.62, 1.00)
                              : k == 1 ? vec3(1.00, 0.16, 0.50)
                              : k == 2 ? vec3(0.46, 0.24, 1.00) * 0.9
                                       : vec3(1.00, 0.55, 0.18) * 0.7;
                sum += colour * (edge * (1.7 + 3.4 * gLoud[k]) + hang * runs * (0.025 + 0.24 * gLoud[k])) * inside;
            }
        }
        last = above;
    }

    sum *= part * (0.42 + 0.44 * swell + 1.00 * kick);
    float grey = dot(sum, vec3(0.333));
    return max(mix(vec3(grey), sum, 1.45), 0.0);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    float dt = songTime();
    bool fresh = songFresh();
    if (songStep(fragCoord, dt, fresh, fragColor)) return;

    vec2 p = (2.0 * fragCoord - iResolution.xy) / iResolution.y;
    vec4 state = songTexel(0, 0);
    float ball = BALL * (1.0 + 0.012 * state.y + 0.040 * state.z);
    vec2 b = p / ball;
    fragColor = vec4(0.0);
    if (dot(b, b) > 1.06) return;

    // Just past the edge it is what it is at the edge, so that read between
    // two texels there the light does not fall off early.
    b *= min(1.0, 0.996 / max(length(b), 1e-4));

    gClock = songClock();
    gLoud = songTexel(3, 0);
    gLoud = clamp(gLoud * vec4(1.05, 1.25, 1.35, 1.35), 0.0, 1.0);
    gRing = state.w * 2.6;
    gStruck = 0.20 * exp(-state.w * 3.2);

    fragColor = vec4(lightIn(b, state.y, state.z), 1.0);
}
