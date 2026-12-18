// Orb: what the music is doing, kept from frame to frame -- Buffer A of
// every look of the Orb theme.
//
// Written for this application, GPL as the rest of it. The way the strings
// of Three lines hear a song, kept in a buffer so a shader can do it too:
// the spectrum in bands, each measured against how loud that band has been
// lately rather than against a fixed level, so a quiet song and a loud one
// both reach the edge of the orb, and followed fast up and slowly down, so
// the wave swells and settles with the music rather than flickering.
//
// The bottom row holds it:
//
//   texels 0 to 31: one band each, 45 Hz to 12 kHz on a log axis
//       x  how far out the band pushes the wave now, nought to one
//       y  the loudest the band has been lately, slowly forgetting
//       z  the quietest it has been lately, slowly forgetting
//       w  the band's level now, smoothed over a few frames
//   texel 32:
//       x  the rings' clock, the part of a second: it runs steadily, faster
//          while the song is loud and with a surge on every kick, so the
//          rings flow with the music; the whole seconds are in texel 33,
//          because half a float cannot count frames past a few seconds
//       y  a kick, at once on the beat and fading over a quarter second
//       z  how loud the song is, all bands together, eased
//       w  the drum as it was last frame, to see a kick start
//   texel 33:
//       x  the clock's whole seconds, up to half an hour
//
// iChannel0 is the sound; iChannel1 is this buffer as it was last frame.

const int BANDS = 32;
const float LOW_HZ = 45.0;
const float HIGH_HZ = 12000.0;

// Below this a band is silence, or the hiss of a quiet passage: no part of
// the music to measure against.
const float SILENCE = 0.08;

vec4 was(int texel) {
    return texelFetch(iChannel1, ivec2(texel, 0), 0);
}

// A band's level: the spectrum row is linear in frequency, so a band is
// read across its width.
float levelOf(int band) {
    float lo = LOW_HZ * pow(HIGH_HZ / LOW_HZ, float(band) / float(BANDS));
    float hi = LOW_HZ * pow(HIGH_HZ / LOW_HZ, float(band + 1) / float(BANDS));
    float sum = 0.0;
    for (int i = 0; i < 4; i++) {
        float hz = mix(lo, hi, (float(i) + 0.5) / 4.0);
        sum += texture(iChannel0, vec2(hz / 22050.0, 0.25)).r;
    }
    return sum / 4.0;
}

float towards(float from, float to, float dt, float seconds) {
    return from + (to - from) * (1.0 - exp(-dt / seconds));
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    if (fragCoord.y > 1.0 || fragCoord.x > float(BANDS + 2)) {
        fragColor = vec4(0.0);
        return;
    }

    int texel = int(fragCoord.x);
    float dt = clamp(iTimeDelta, 0.0, 0.1);

    if (texel < BANDS) {
        float heard = levelOf(texel);
        vec4 prev = was(texel);
        if (iFrame < 2) {
            fragColor = vec4(0.0, heard + 0.15, heard, heard);
            return;
        }

        float now = towards(prev.w, heard, dt, 0.04);

        // The band's own range: the ceiling jumps to anything louder and
        // forgets over a few seconds, the floor follows anything quieter
        // quickly and anything louder slowly.
        float ceiling = now > prev.y ? now : towards(prev.y, now, dt, 3.5);
        float floorLevel = now < prev.z ? towards(prev.z, now, dt, 0.4)
                                        : towards(prev.z, now, dt, 9.0);
        float spread = max(ceiling - floorLevel, 0.14);
        float target = clamp((now - floorLevel) / spread, 0.0, 1.0);
        target *= smoothstep(SILENCE, SILENCE + 0.12, now);

        // Fast up, slowly down: a swell and a settling, not a flicker.
        float push = towards(prev.x, target, dt, target > prev.x ? 0.07 : 0.25);
        fragColor = vec4(push, ceiling, floorLevel, now);
        return;
    }

    // The orb's own state.
    vec4 prev = was(BANDS);
    vec4 whole = was(BANDS + 1);
    float drum = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) drum = lw_drums.w;
    if (iFrame < 2) {
        fragColor = texel == BANDS ? vec4(0.0, 0.0, 0.0, drum) : vec4(0.0);
        return;
    }

    float loud = 0.0;
    for (int i = 0; i < 8; i++) {
        loud += was(i * 4 + 1).x;
    }
    loud = towards(prev.z, loud / 8.0, dt, 0.5);

    bool struck = drum > 0.5 && prev.w <= 0.5;
    float kick = max(drum, prev.y * exp(-dt / 0.25));
    if (struck) kick = max(kick, 0.7 + 0.3 * drum);

    float clock = prev.x + dt * (0.35 + 1.4 * loud + 2.4 * kick * kick);
    float seconds = whole.x;
    if (clock >= 1.0) {
        clock -= 1.0;
        seconds = mod(seconds + 1.0, 1800.0);
    }

    fragColor = texel == BANDS ? vec4(clock, kick, loud, drum) : vec4(seconds, 0.0, 0.0, 0.0);
}
