// The sound, drawn plainly: the spectrum as soft columns rising from the
// floor, and the waveform as a thin line across the middle. Written the
// way any Shadertoy shader is, so it doubles as an example of one.
//
// iChannel0 is the sound: row 0 (y = 0.25) the spectrum, row 1 (y = 0.75)
// the waveform.

float spectrumAt(float x) {
    // Low notes take more of the width than high ones, the way they are
    // heard.
    float place = pow(x, 2.0) * 0.5;
    return texture(iChannel0, vec2(place, 0.25)).x;
}

float waveAt(float x) {
    return texture(iChannel0, vec2(x, 0.75)).x;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;

    // Columns: sixty-four of them, with a little room between.
    float columns = 64.0;
    float column = floor(uv.x * columns);
    float inColumn = fract(uv.x * columns);
    float level = spectrumAt((column + 0.5) / columns);

    float height = level * 0.55;
    float body = step(uv.y, height) * smoothstep(0.0, 0.15, inColumn) *
                 smoothstep(1.0, 0.85, inColumn);
    float halo = exp(-max(uv.y - height, 0.0) * 40.0) * 0.35 * level;

    // Cool at the bottom of the sound, warm at the top.
    vec3 hue = mix(vec3(0.2, 0.55, 1.0), vec3(1.0, 0.35, 0.55), uv.x);
    hue *= 0.6 + 0.4 * sin(iTime * 0.3 + uv.x * 3.0);
    vec3 colour = hue * (body * (0.35 + 0.65 * uv.y / max(height, 0.001)) + halo);

    // The waveform, a line about the middle.
    float wave = (waveAt(uv.x) - 0.5) * 0.5 + 0.62;
    float line = exp(-abs(uv.y - wave) * iResolution.y * 0.35);
    colour += vec3(0.85, 0.9, 1.0) * line * 0.8;

    fragColor = vec4(colour, 1.0);
}
