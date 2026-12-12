// Synthwave Horizon: driving into a neon sunset.
//
// Written for this application. The look is the outrun one everybody knows
// from eighties record sleeves: a glowing grid running away to the horizon,
// a striped sun sinking behind a range of dark mountains, a sky going from
// violet to rose. The idea of letting the music raise the mountains is
// johnstoecker's sunsetgrid's, an outrun music visualizer, credited in
// THIRD_PARTY_NOTICES.md; its code was not used, and the drawing here is
// this file's own.
//
// The mountains on either side are the spectrum, the low notes nearest the
// sun; the sun swells on the kick and its stripes drift up with the beat;
// the grid flashes on every kick and the stars twinkle with the hi-hat.
//
// iChannel0 is the sound.

const float PI = 3.14159265;

float spectrum(float x) {
    return texture(iChannel0, vec2(x, 0.25)).x;
}

float hash(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float noise(float x) {
    float i = floor(x);
    float f = fract(x);
    float a = fract(sin(i * 127.1) * 43758.5453);
    float b = fract(sin((i + 1.0) * 127.1) * 43758.5453);
    return mix(a, b, f * f * (3.0 - 2.0 * f));
}

// How loud the spectrum is around a place along it: a wide, weighted
// average, so a peak is the shoulder of a hill and not one loud bin.
float around(float bin) {
    float sum = 0.0;
    float weight = 0.0;
    for (int i = -5; i <= 5; ++i) {
        float w = exp(-float(i * i) / 8.0);
        sum += spectrum(max(bin + float(i) * 0.006, 0.0)) * w;
        weight += w;
    }
    return sum / weight;
}

// The music's share of the ridge, measured at a handful of places across
// the screen and drawn as a smooth curve between them: the spectrum moves
// every frame, and read under every pixel it is a saw. Measured at fixed
// places, a range rises and settles as a whole.
float musicAt(float t) {
    const float PLACES = 12.0;
    float at = t * PLACES;
    float k = floor(at);
    float f = at - k;
    float a = around(pow(k / PLACES, 1.5) * 0.4 + 0.004);
    float b = around(pow(min(k + 1.0, PLACES) / PLACES, 1.5) * 0.4 + 0.004);
    return mix(a, b, f * f * (3.0 - 2.0 * f));
}

// The mountains' height at a place across the screen: a ridge of their own,
// rolling rather than jagged, raised by the music. Low where the sun is, so
// the sun shows.
float mountain(float x) {
    float side = abs(x);
    float ridge = 0.035 + 0.05 * noise(side * 5.0 + 3.0) + 0.012 * noise(side * 13.0);
    float t = clamp((side - 0.12) / 0.75, 0.0, 1.0);
    float open = smoothstep(0.08, 0.32, side);
    return (ridge + 0.2 * musicAt(t)) * open;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 res = iResolution.xy;
    vec2 p = (fragCoord - 0.5 * res) / res.y;

    float kick = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) {
        kick = lw_drums.w;
    }
    float hat = lw_drums.z;

    const float horizon = -0.06;
    vec3 col;

    if (p.y > horizon) {
        // --- the sky -----------------------------------------------------
        float up = (p.y - horizon) / (0.5 - horizon);
        col = mix(vec3(1.0, 0.33, 0.45), vec3(0.32, 0.08, 0.42), smoothstep(0.0, 0.55, up));
        col = mix(col, vec3(0.06, 0.02, 0.13), smoothstep(0.45, 1.0, up));

        // Stars, high up, twinkling with the hi-hat.
        vec2 cell = floor(p * 90.0);
        float star = hash(cell);
        if (star > 0.985 && up > 0.35) {
            vec2 at = fract(p * 90.0) - 0.5;
            float glint = exp(-dot(at, at) * 60.0);
            float twinkle = 0.5 + 0.5 * sin(iTime * 3.0 + star * 50.0) + hat * 0.8;
            col += vec3(0.9, 0.85, 1.0) * glint * twinkle * smoothstep(0.35, 0.7, up);
        }

        // --- the sun ------------------------------------------------------
        vec2 sunAt = vec2(0.0, horizon + 0.16);
        float radius = 0.2 * (1.0 + 0.05 * kick);
        vec2 s = p - sunAt;
        float d = length(s);

        // Its glow, over the sky round it.
        col += vec3(1.0, 0.3, 0.5) * exp(-max(d - radius, 0.0) * 9.0) * (0.35 + 0.35 * kick);

        if (d < radius) {
            float down = clamp(-s.y / radius, 0.0, 1.0);
            vec3 sun = mix(vec3(1.0, 0.86, 0.3), vec3(1.0, 0.22, 0.55), smoothstep(-0.7, 0.9, -s.y / radius));
            // Stripes cut through its lower half, thicker towards the bottom,
            // drifting up.
            float stripes = fract(s.y * 26.0 - iTime * 0.35);
            float cut = step(stripes, down * 0.55) * step(0.02, down);
            float edge = smoothstep(radius, radius - 0.003, d);
            col = mix(col, sun, edge * (1.0 - cut));
        }

        // --- the mountains -------------------------------------------------
        float top = horizon + mountain(p.x);
        float pixel = 1.0 / res.y;

        // Covered by the rock over a pixel and a half rather than at once,
        // so the ridge is a line and not a staircase.
        float covered = smoothstep(top + pixel * 0.75, top - pixel * 0.75, p.y);
        if (covered > 0.0) {
            float below = max(top - p.y, 0.0);
            vec3 rock = mix(vec3(0.1, 0.03, 0.18), vec3(0.03, 0.01, 0.07), smoothstep(0.0, 0.12, below));
            col = mix(col, rock, covered);
        }

        // A neon line along the ridge, glowing a little either side of it.
        float off = abs(p.y - top) / pixel;
        col += vec3(0.35, 0.85, 1.0) * (exp(-off * 0.6) * 0.9 + exp(-off * 0.12) * 0.12) *
               (0.8 + 0.6 * kick) * smoothstep(0.08, 0.32, abs(p.x));
    } else {
        // --- the ground: a grid running towards us --------------------------
        float depth = horizon - p.y;
        float z = 0.16 / depth;
        vec2 ground = vec2(p.x * z * 7.0, z * 1.6 + iTime * 2.2);
        vec2 width = fwidth(ground);
        vec2 grid = abs(fract(ground - 0.5) - 0.5) / max(width, vec2(1e-4));
        float line = 1.0 - min(min(grid.x, grid.y), 1.0);
        float fade = exp(-z * 0.12);

        col = mix(vec3(0.03, 0.0, 0.07), vec3(0.16, 0.02, 0.2), fade);
        vec3 neon = mix(vec3(1.0, 0.18, 0.75), vec3(0.35, 0.8, 1.0), 0.25 + 0.25 * sin(iTime * 0.3));
        col += neon * line * fade * (0.75 + 1.1 * kick);
        // The sun's light lying on the ground near the horizon.
        col += vec3(1.0, 0.3, 0.55) * exp(-depth * 18.0) * 0.35 * (1.0 + kick);
    }

    // A haze along the horizon, and faint scanlines over everything.
    col += vec3(1.0, 0.35, 0.6) * exp(-abs(p.y - horizon) * 60.0) * 0.25;
    col *= 0.94 + 0.06 * sin(fragCoord.y * PI * 0.5);

    vec2 v = fragCoord / res - 0.5;
    col *= 1.0 - 0.6 * dot(v, v);

    fragColor = vec4(col, 1.0);
}
