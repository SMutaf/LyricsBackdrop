// Ridgelines: the spectrum's recent past. Buffer A of the Ridgelines theme.
//
// Written for this application. The bottom row of the buffer is the
// spectrum as it is now, laid out with the low notes in the middle and the
// high ones out to both sides; every row above it is the row below it as it
// was the frame before. So the buffer is the last few seconds of the
// spectrum, the newest at the bottom, scrolling up a row a frame, and the
// picture (ridge.glsl) draws a few dozen of its rows as lines.
//
// iChannel0 is the sound; iChannel1 is this buffer as it was last frame.
//
//   r: how loud, at this place across and this long ago

float spectrum(float x) {
    return texture(iChannel0, vec2(x, 0.25)).x;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 res = iResolution.xy;

    if (fragCoord.y < 1.0) {
        // Now: the middle is the bass, the sides the treble, the same on
        // both. Each place is the loudest of a few bins, so a narrow peak is
        // not lost between two.
        float across = abs(fragCoord.x / res.x * 2.0 - 1.0);
        float bin = pow(across, 1.15) * 0.3 + 0.003;
        float level = max(spectrum(bin), max(spectrum(bin + 0.002), spectrum(bin - 0.002)));
        // The treble is quieter; lifted a little, so the sides move too.
        // The bass, which every song is loudest in, is held back a little
        // so the middle is a range and not a single tower.
        level *= 0.65 + 1.1 * across;
        fragColor = vec4(clamp(level, 0.0, 1.5), 0.0, 0.0, 1.0);
        return;
    }

    if (iFrame < 2) {
        fragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    // Then: the row below, as it was.
    vec2 below = vec2(fragCoord.x, fragCoord.y - 1.0) / res;
    fragColor = vec4(texture(iChannel1, below).r, 0.0, 0.0, 1.0);
}
