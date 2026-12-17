// Particle field: the picture. Reads the particles' points (see
// field_sim.glsl) and colours them by how fast they are going: the ones
// drifting on the current a deep blue, the ones the music has just thrown
// warmer and brighter, the way a wake lights up.
//
// Written for this application.
//
// iChannel0 is the points: .r how many particles landed on a pixel, .g how
// fast they were going between them. iChannel1 is the sound.

vec2 pointsAt(vec2 uv) {
    return texture(iChannel0, uv).rg;
}

vec3 palette(float speed) {
    // Still, drifting, stirred, thrown.
    vec3 still = vec3(0.10, 0.16, 0.55);
    vec3 drifting = vec3(0.18, 0.55, 1.00);
    vec3 stirred = vec3(0.75, 0.45, 1.00);
    vec3 thrown = vec3(1.00, 0.85, 0.75);
    vec3 c = mix(still, drifting, smoothstep(0.0, 0.06, speed));
    c = mix(c, stirred, smoothstep(0.06, 0.18, speed));
    c = mix(c, thrown, smoothstep(0.18, 0.45, speed));
    return c;
}

float fieldHash(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;
    vec2 texel = 1.0 / iChannelResolution[0].xy;

    float kick = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) kick = lw_drums.w;

    // The points themselves, sharp.
    vec2 here = pointsAt(uv);
    float count = here.x;
    float speed = count > 0.0 ? here.y / count : 0.0;

    // And a soft glow round them, from a few points either side.
    vec2 glow = vec2(0.0);
    for (int i = 0; i < 8; i++) {
        float a = float(i) * 0.785398;
        vec2 off = vec2(cos(a), sin(a)) * texel * 3.0;
        glow += pointsAt(uv + off);
    }
    glow /= 8.0;
    float glowSpeed = glow.x > 0.0 ? glow.y / glow.x : 0.0;

    // How many particles there are to a pixel is about one on an even
    // screen; brightness comes on quickly and then saturates, so a crowded
    // current is a bright line and not a white smear.
    float bright = 1.0 - exp(-count * 0.55);
    float haze = 1.0 - exp(-glow.x * 0.35);

    vec3 colour = vec3(0.006, 0.008, 0.02);
    colour += palette(glowSpeed) * haze * 0.35;
    colour += palette(speed) * bright * (0.85 + 0.6 * smoothstep(0.1, 0.4, speed));

    // A kick lifts everything a little: a lift, not a flash.
    colour *= 1.0 + 0.12 * kick;

    // Drawn see-through, the dark between the particles is the
    // wallpaper's: coverage from how bright it is. Dithered, so the haze
    // does not band.
    float n = fieldHash(fragCoord) + fieldHash(fragCoord + 17.31) - 1.0;
    float lum = dot(colour, vec3(0.2126, 0.7152, 0.0722));
    float a = clamp(smoothstep(0.06, 0.45, lum) * 0.95 + n * 3.0 / 255.0, 0.0, 1.0);
    colour += n / 255.0;
    fragColor = vec4(lw_seeThrough > 0.5 ? clamp(colour / max(a, 0.02), 0.0, 1.0) : colour,
                     lw_seeThrough > 0.5 ? a : 1.0);
}
