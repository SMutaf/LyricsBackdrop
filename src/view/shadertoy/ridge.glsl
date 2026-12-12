// Ridgelines: the last few seconds of the music as a range of ridges, white
// lines on black stacked one behind another, the newest in front, each
// hiding what is behind it.
//
// Written for this application. The look is that of the famous stacked
// plot of a pulsar's signal, which so many record sleeves and posters have
// borrowed; making it out of a song's spectrum is the idea of 0xekez's
// joy-divisions-cover-generation (MIT), credited in THIRD_PARTY_NOTICES.md.
// No code from it.
//
// Buffer A (ridge_sim.glsl) keeps the spectrum's recent past, the newest at
// its bottom row. Here a few dozen of its rows are drawn as lines, front to
// back, and the first line found above a pixel is the one that pixel
// belongs to: it is on the line, or under it, in the black that hides the
// lines behind.
//
// iChannel0 is Buffer A; iChannel1 the sound; iChannel3 the cover, whose
// colour the newest line takes a little of.

const int LINES = 44;

// How many rows of the buffer lie between one line and the next: the lines
// creep up by one row a frame, and a line takes this many frames to reach
// where the one behind it was.
const float ROWS_APART = 5.0;

float history(float across, float row) {
    float y = (row + 0.5) / iChannelResolution[0].y;
    return texture(iChannel0, vec2(across, y)).r;
}

float hash(float n) {
    return fract(sin(n * 91.345) * 47453.5453);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 res = iResolution.xy;
    vec2 p = (fragCoord - 0.5 * res) / res.y;

    float kick = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) {
        kick = lw_drums.w;
    }

    // The plot: as wide as it is a little more than half tall, a little
    // above the middle, so the words have room under it.
    const float halfWidth = 0.34;
    const float front = -0.17;
    const float back = 0.38;
    const float tall = 0.13;

    float across = (p.x + halfWidth) / (2.0 * halfWidth);
    float pixel = 1.0 / res.y;

    vec3 paper = vec3(0.012, 0.012, 0.016);
    vec3 col = paper;
    // How much of the pixel is the range, for a range drawn see-through
    // over the wallpaper: the paper under the lines hides the lines behind
    // it, as it should, and there is nothing round the range at all.
    float covered = 0.0;

    // The cover's colour, made bright, for the front line.
    vec3 cover = texture(iChannel3, vec2(0.5, 0.5)).rgb + texture(iChannel3, vec2(0.3, 0.7)).rgb;
    float coverTop = max(max(cover.r, cover.g), cover.b);
    vec3 accent = coverTop > 0.05 ? mix(vec3(1.0), cover / coverTop, 0.55) : vec3(1.0);

    if (across > 0.0 && across < 1.0) {
        // Strong in the middle and dying away towards the ends, as the
        // pulses do: the ends of every line are flat.
        float x = across - 0.5;
        float shape = exp(-x * x / 0.06) * 0.92 + 0.08 * (1.0 - smoothstep(0.35, 0.5, abs(x)));

        for (int k = 0; k < LINES; ++k) {
            float fk = float(k);
            float base = front + fk * (back - front) / float(LINES);
            // Loud passages squeezed, so a peak stands tall without
            // climbing over a dozen lines behind it.
            float level = 1.0 - exp(-1.6 * history(across, fk * ROWS_APART));
            // A little grain of its own to every line, so a quiet stretch
            // is still a range and not a ruler.
            float grain = (hash(floor(across * 160.0) + fk * 17.0) - 0.5) * 0.004;
            float height = level * shape * tall + grain * shape;
            float curve = base + height;

            if (p.y <= curve + 1.5 * pixel) {
                float off = abs(p.y - curve) / pixel;
                float line = 1.0 - smoothstep(0.6, 1.7, off);
                // Further back is dimmer; the newest line takes the cover's
                // colour and flashes on the kick.
                float near = 1.0 - fk / float(LINES);
                vec3 lineColour = k == 0 ? accent * (1.0 + 0.8 * kick) : vec3(0.92 + 0.08 * near);
                lineColour *= 0.55 + 0.45 * near;
                col = mix(paper, lineColour, line);
                // Below the front line the paper thins away to nothing,
                // so the range stands on the wallpaper.
                covered = k == 0 ? 1.0 - smoothstep(0.0, 0.035, curve - 1.5 * pixel - p.y) : 1.0;
                // And its ends, where every line is flat, fade out too.
                covered *= smoothstep(0.0, 0.14, across) * smoothstep(0.0, 0.14, 1.0 - across);
                covered = max(covered, line);
                break;
            }
        }
    }

    vec2 v = fragCoord / res - 0.5;
    col *= 1.0 - 0.5 * dot(v, v);
    fragColor = vec4(col, covered);
}
