// Orb, Bubble: a soap bubble with the wallpaper seen through it.
//
// Written for this application, GPL as the rest of it. What it does to the
// music is worked out in orb_bubble_sim.glsl: how it trembles, and the small
// bubbles thrown off it. Its colours are a soap film's own: the film runs down
// and is thin at the top and thick below, the song stirs it, and every bar of the
// spectrum thickens it at a height of its own, the bass at the foot and the
// treble at the top, so the bands of colour move with the notes.

#define SONG_FROM iChannel0
#define SONG_ROW 0
#include "orb_song.glsl"
#include "orb_room.glsl"

const float BALL = 0.60;

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return mix(mix(hash12(i), hash12(i + vec2(1.0, 0.0)), f.x),
               mix(hash12(i + vec2(0.0, 1.0)), hash12(i + vec2(1.0, 1.0)), f.x), f.y);
}

vec3 filmTexel(int i) {
    return texelFetch(iChannel0, ivec2(i % SONG_WIDE, 12 + i / SONG_WIDE), 0).rgb;
}

// The colour of a film so many nanometres thick, light going through it so
// steeply: one is straight.
vec3 film(float thick, float steep) {
    float further = thick * sqrt(1.0 - (1.0 - steep * steep) / (1.33 * 1.33));
    float at = clamp(further / 1000.0, 0.0, 0.999) * 127.0;
    int i = int(at);
    return mix(filmTexel(i), filmTexel(i + 1), at - float(i));
}

// A film as it is seen: what the room and the lamps come to on it, over what
// is behind it. q is where on the ball, seen from the front.
vec3 filmed(vec3 wall, vec2 q, float z, vec3 colour, float much, float bright, float dark) {
    float grazing = 0.035 + 0.965 * pow(1.0 - z, 3.6);
    vec3 way = reflect(vec3(0.0, 0.0, -1.0), vec3(q, z));
    vec3 back = reflect(vec3(0.0, 0.0, -1.0), normalize(vec3(-q, z)));
    vec3 round_ = roomAt(way);
    round_ = mix(round_, vec3(dot(round_, vec3(0.3, 0.6, 0.1))), 0.6);
    vec3 lamps = (lampsAt(way) + lampsAt(back) * 0.55) * 2.6;

    vec3 thrown = colour * (round_ * 1.15 + mix(0.62, 0.58, dark)) * (0.17 + 2.7 * grazing)
                  + lamps * mix(vec3(1.0), colour * 1.7, 0.55) * (0.40 + 0.8 * grazing);
    vec3 seen = wall * (1.0 - clamp(colour * (0.06 + 0.62 * grazing), 0.0, 0.75) * much);
    seen *= 1.0 - 0.12 * smoothstep(0.60, 0.0, z) * much;
    seen = lit(seen, thrown * bright * much);
    float r = sqrt(max(1.0 - z * z, 0.0));
    return lit(seen, colour * pow(smoothstep(0.86, 0.995, r), 4.0) * 0.85 * much);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 p = (2.0 * fragCoord - iResolution.xy) / iResolution.y;
    vec4 state = songTexel(0, 0);
    vec4 more = songTexel(2, 0);
    vec4 loud = songTexel(3, 0);
    float swell = state.y;
    float kick = state.z;
    float clock = songClock();
    float dark = 1.0 - lw_scene.z;

    float ball = BALL * (1.0 + 0.020 * swell + 0.045 * kick);
    vec2 b = p / ball;
    float a = atan(b.y, b.x + 1e-5);
    float room = 1.0 - smoothstep(0.72, 1.0, length(p));

    // Its edge, in as many lobes as tremble, each slowly turning.
    float edge = 1.0;
    for (int m = 0; m < 5; ++m) {
        float out_ = texelFetch(iChannel0, ivec2(m, 9), 0).x;
        float turn = clock * ((m & 1) == 0 ? 0.42 : -0.34) + float(m) * 1.9 + 0.6;
        edge += out_ * sin(float(m + 2) * a + turn);
    }
    // Only the edge has lobes: towards the middle, where every direction meets,
    // they are gone.
    float r = length(b);
    r /= mix(1.0, edge, smoothstep(0.0, 1.0, r));
    float pixel = 2.0 / (iResolution.y * ball);
    float here = smoothstep(pixel, -pixel, r - 1.0);

    vec3 wall = wallAt(p, 0.0);
    vec3 seen = wall;

    // A breath of shade under it, and of its own colours round it.
    float off = max(r - 1.0, 0.0);
    seen *= 1.0 - 0.13 * exp(-pow(max(length(b + vec2(0.0, 0.09)) - 1.0, 0.0) * 4.0, 1.2)) * room;
    vec3 round_ = film(330.0 + 120.0 * sin(2.0 * a + clock * 0.3), 0.6);
    float ring = (off - state.w * 1.4) / 0.05;
    // Only round it: within, where its colours meet from every side, they
    // would show as a star.
    seen = lit(seen, round_ * room * room * mix(0.5, 1.0, dark) * smoothstep(0.70, 1.0, r)
                         * (exp(-pow(off * 3.4, 1.1)) * (0.04 + 0.10 * swell + 0.22 * kick)
                            + exp(-ring * ring) * exp(-state.w * 5.0) * 0.09));

    // The small ones, behind it.
    for (int i = 0; i < 10; ++i) {
        vec4 at = texelFetch(iChannel0, ivec2(i, 10), 0);
        if (at.w < 0.0) continue;
        vec2 to = b - at.xy;
        if (dot(to, to) > 0.03) continue;
        vec4 way = texelFetch(iChannel0, ivec2(i, 11), 0);
        // Blown up as it leaves, and gone with a start.
        float size = at.z * smoothstep(0.0, 0.16, at.w) * (1.0 + 0.35 * smoothstep(way.w - 0.09, way.w, at.w));
        float far = length(to) / max(size, 1e-3);
        float fine = pixel / max(size, 1e-3);
        float on = smoothstep(fine, -fine, far - 1.0) * (1.0 - smoothstep(way.w - 0.07, way.w, at.w)) * room;
        if (on <= 0.0) continue;
        vec2 q = to / size * min(1.0, 0.9995 / max(far, 1e-4));
        float z = sqrt(max(1.0 - dot(q, q), 0.0));
        vec3 colour = film(mix(520.0, 170.0, 0.5 + 0.5 * q.y) + 260.0 * way.z + 40.0 * sin(clock + way.z * 9.0), z);
        colour = max(mix(vec3(dot(colour, vec3(0.333))), colour, 1.75), 0.0);
        seen = mix(seen, filmed(seen, q, z, colour, 1.0, 1.05, dark), on);
    }

    if (here > 0.0) {
        vec2 q = normalize(b + 1e-6) * min(r, 0.9995);
        float z = sqrt(1.0 - dot(q, q));

        // The film, running down and stirred: the louder, the more.
        float stirs = 0.35 + 0.75 * swell;
        vec2 s = q / (1.0 + 0.65 * z);
        vec2 w = vec2(noise(s * 1.6 + clock * 0.22), noise(s * 1.6 + 5.2 - clock * 0.18)) - 0.5;
        vec2 v = vec2(noise(s * 2.4 + 2.0 * w + 1.7), noise(s * 2.4 + 2.0 * w + 8.3)) - 0.5;
        float lean = q.y + 0.34 * q.x + (0.50 + 0.30 * stirs) * w.y + 0.30 * v.x;
        float thick = mix(690.0, 105.0, pow(smoothstep(-1.25, 1.20, lean), 0.80));

        // Its bars, from the foot up, and the kick running over it from the
        // middle out.
        float bar = barAt(0.02 + 0.96 * clamp(0.5 + 0.5 * (q.y + 0.35 * w.x), 0.0, 1.0));
        float wave = (r - state.w * 2.4) / 0.20;
        thick += 165.0 * bar * bar + 120.0 * exp(-wave * wave) * exp(-state.w * 2.6);
        thick += (noise(vec2(s.x * 1.3, s.y * 5.0) + 3.2 * v) - 0.5) * (95.0 + 70.0 * stirs);
        thick += (noise(vec2(s.x * 3.0, s.y * 13.0) + 6.0 * v) - 0.5) * 26.0;
        thick += (6.0 + 30.0 * loud.w + 24.0 * more.z) * sin(r * 30.0 - clock * 7.0) * smoothstep(0.60, 1.0, r);

        vec3 colour = film(max(thick, 30.0), z);
        colour = max(mix(vec3(dot(colour, vec3(0.333))), colour, 1.75), 0.0);

        vec3 behind = mix(wall, seen, 0.85);
        float bright = 0.52 + 0.18 * swell + 0.50 * kick + 0.30 * bar + 0.25 * more.w * smoothstep(0.7, 1.0, r);
        seen = mix(seen, filmed(behind, q, z, colour, 1.0, bright, dark), here);
    }

    fragColor = laidOver(seen, wall, 0.0, fragCoord);
}
