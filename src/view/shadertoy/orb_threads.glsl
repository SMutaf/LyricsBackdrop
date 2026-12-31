// Orb, Threads: a ball wound of threads of light, each a part of the spectrum.
//
// Written for this application, GPL as the rest of it. The threads are strung
// in orb_threads_sim.glsl, which says how they answer the song, and drawn into
// a picture of their own: .r how much thread is on a pixel, .g that much of
// which one, .b the light round it and .a how thickly they lie there. Here they
// get their colours, a dark to be seen against and a glow within.

#define SONG_FROM iChannel2
#define SONG_ROW 128
#include "orb_song.glsl"

const float BALL = 0.57;

float hash12(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

// From the foot up: blue, violet, pink, orange and gold, linear.
vec3 threadColour(float which) {
    vec3 c = mix(vec3(0.021, 0.305, 1.00), vec3(0.188, 0.117, 1.00), smoothstep(0.00, 0.33, which));
    c = mix(c, vec3(1.00, 0.061, 0.305), smoothstep(0.30, 0.58, which));
    c = mix(c, vec3(1.00, 0.223, 0.102), smoothstep(0.56, 0.82, which));
    return mix(c, vec3(1.00, 0.578, 0.188), smoothstep(0.80, 1.00, which));
}

vec3 toScreen(vec3 c) {
    return clamp(1.055 * pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.4)) - 0.055, 0.0, 1.0);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 p = (2.0 * fragCoord - iResolution.xy) / iResolution.y;
    vec4 state = songTexel(0, 0);
    vec4 loud = songTexel(3, 0);
    float dark = 1.0 - lw_scene.z;
    float r = length(p / BALL);
    float room = 1.0 - smoothstep(0.76, 1.0, length(p));

    // The dark it is seen against, deeper on a light wallpaper, and none
    // where it is not wanted, which is lw_options.x at nought.
    float cover = exp(-pow(max(r - 0.35, 0.0) * 1.22, 2.8)) * mix(0.90, 0.72, dark) * room * lw_options.x;
    vec3 under = vec3(0.0012, 0.0016, 0.0060);

    // The glow in the middle of it, lit by the bass, and what a kick throws.
    float high = smoothstep(-0.75, 0.75, (p.y + 0.3 * p.x) / BALL);
    vec3 inner = mix(vec3(0.10, 0.38, 1.00), vec3(1.00, 0.22, 0.52), high);
    float ring = (r - 1.0 - state.w * 1.5) / 0.055;
    vec3 light = inner * (exp(-r * r * 2.1) * (0.030 + 0.16 * loud.x + 0.20 * state.z)
                          + exp(-ring * ring) * exp(-state.w * 5.0) * 0.07 * room);
    vec3 glow = 1.0 - exp(-light);
    float much = max(glow.r, max(glow.g, glow.b));
    vec4 drawn = vec4(under * cover * (1.0 - much) + glow, much + cover * (1.0 - much));

    vec4 seen = textureLod(iChannel0, fragCoord / iResolution.xy, 0.0);
    if (seen.b > 0.0005) {
        // The light round them takes its colour from how high it is, near
        // enough that of the thread it is of.
        float up = clamp((p.y * 0.966 + p.x * 0.257) / (BALL * 1.06), -1.0, 1.0);
        float round_ = 1.0 - exp(-seen.b * (0.20 + 0.18 * state.y + 0.30 * state.z));
        vec3 c = threadColour(0.5 + asin(up) / 3.14159265);
        drawn = vec4(drawn.rgb * (1.0 - round_) + c * round_, drawn.a + round_ * (1.0 - drawn.a));
    }
    if (seen.r > 0.0005) {
        float on = clamp(seen.r, 0.0, 0.98);
        vec3 c = threadColour(seen.g / seen.r);
        // Whiter the brighter it is, and where threads lie close together.
        float white = 0.42 * smoothstep(0.66, 1.0, seen.r) + 0.30 * smoothstep(1.2, 3.6, seen.a);
        c = mix(c, vec3(1.0, 0.96, 0.92), white);
        drawn = vec4(drawn.rgb * (1.0 - on) + c * on, drawn.a + on * (1.0 - drawn.a));
    }

    float n = hash12(fragCoord) + hash12(fragCoord + 17.31) - 1.0;
    vec3 colour = drawn.a > 1e-3 ? drawn.rgb / drawn.a : vec3(0.0);
    fragColor = vec4(toScreen(colour) + n / 255.0, clamp(drawn.a + n * step(0.002, drawn.a) * 2.0 / 255.0, 0.0, 1.0));
}
