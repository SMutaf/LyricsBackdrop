// What the music is doing, kept from frame to frame: Buffer A of the Deep
// Sea and Galaxy themes.
//
// Written for this application. A shader with no memory can only answer
// the spectrum as it is this frame, and the spectrum as it is says little
// about a song: a chorus is only a few decibels louder than its verse, and
// a kick is over before a picture has moved. So this keeps what a picture
// needs to feel the song, in two texels along the bottom row, and the
// picture reads them (see beatState() in the shaders that use it):
//
//   texel 0: x  the flow's clock, which runs faster on a kick, so the
//               picture surges on the beat rather than flickering on it:
//               the part of a second, with the whole seconds in texel 2,
//               because the buffer keeps half a float, and in half a float
//               a clock past a few seconds no longer counts a frame
//            y  how far into its loud part the song is, from nought at
//               the quietest it has lately been to one at the loudest
//            z  a kick, at once on the beat and fading over a beat
//            w  seconds since the last kick
//   texel 1: x  the level now, smoothed over a few frames, in the
//               spectrum's own measure (decibels, nought to one)
//            y  the quietest it has lately been, slowly forgetting
//            z  the loudest it has lately been, slowly forgetting
//            w  the kick as it was last frame, to see it start
//   texel 2: x  the flow clock's whole seconds, up to half an hour
//            y  seconds between the last two kicks, so that what the kick
//               before the last started can be let finish
//
// The ideas, none of them anyone's code: a level is only loud against the
// song's own recent range (the slow averages and decaying peaks of
// MilkDrop's bass_att presets, and FastLED's drop detector measuring
// against moving baselines); and an envelope that rises at once and falls
// slowly reads as on the beat.
//
// iChannel0 is the sound; iChannel1 is this buffer as it was last frame.

float level() {
    // The whole of the spectrum up to the cymbals, as one number, spaced
    // closer at the low end. Not the low end alone: a chorus has the same
    // kick as its verse, and is louder because more is playing over it.
    float sum = 0.0;
    for (int i = 0; i < 16; ++i) {
        float x = 0.002 + 0.33 * pow((float(i) + 0.5) / 16.0, 2.0);
        sum += texture(iChannel0, vec2(x, 0.25)).x;
    }
    return sum / 16.0;
}

// Below this the sound is silence -- between songs, paused -- which is no
// part of a song's range.
const float SILENCE = 0.06;

vec4 was(int texel) {
    return texelFetch(iChannel1, ivec2(texel, 0), 0);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    if (fragCoord.y > 1.0 || fragCoord.x > 3.0) {
        fragColor = vec4(0.0);
        return;
    }

    int texel = int(fragCoord.x);
    float dt = clamp(iTimeDelta, 0.0, 0.1);
    float heard = level();

    // A kick: the application's own drum when it tells them apart, and the
    // beat when it does not.
    float drum = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) drum = lw_drums.w;

    if (iFrame < 2) {
        fragColor = texel == 0 ? vec4(0.0, 0.0, 0.0, 10.0)
                  : texel == 1 ? vec4(heard, 1.0, 0.0, 0.0)
                               : vec4(0.0, 10.0, 0.0, 0.0);
        return;
    }

    vec4 a = was(0);
    vec4 b = was(1);

    // The level, over about a tenth of a second.
    float now = mix(b.x, heard, 1.0 - exp(-dt / 0.12));

    // The song's range: the floor follows a quieter level at once and a
    // louder one only over a minute, the ceiling the other way about, so
    // a chorus is measured against the verse before it, and is still
    // bright at its end rather than got used to.
    float floorLevel = b.y;
    float ceiling = b.z;
    if (now > SILENCE) {
        if (ceiling < floorLevel) {
            // The first sound heard: the range starts at it, not at the
            // silence before it.
            floorLevel = now;
            ceiling = now;
        }
        floorLevel = now < floorLevel ? now
                                      : floorLevel + (now - floorLevel) * (1.0 - exp(-dt / 45.0));
        ceiling = now > ceiling ? now : ceiling + (now - ceiling) * (1.0 - exp(-dt / 90.0));
    }
    // A range too narrow to mean anything is widened, so a song that never
    // changes is somewhere in the middle and not flung from end to end.
    float spread = max(ceiling - floorLevel, 0.06);
    float loud = ceiling < floorLevel ? 0.5 : clamp((now - floorLevel) / spread, 0.0, 1.0);
    // Eased in slowly, so the picture swells rather than jitters.
    float swell = mix(a.y, loud, 1.0 - exp(-dt / 0.6));

    // A kick starts when the drum crosses a half on its way up.
    bool struck = drum > 0.5 && b.w <= 0.5;
    float since = struck ? 0.0 : min(a.w + dt, 10.0);
    float kick = max(drum, a.z * exp(-dt / 0.28));
    if (struck) kick = max(kick, 0.6 + 0.4 * drum);

    // The clock: steady, a little faster in the loud part, and a surge on
    // every kick.
    float clock = a.x + dt * (0.55 + 0.7 * swell + 2.6 * kick * kick);
    vec4 c = was(2);
    float whole = c.x;
    float gap = struck ? a.w : c.y;
    if (clock >= 1.0) {
        clock -= 1.0;
        whole = mod(whole + 1.0, 1800.0);
    }

    fragColor = texel == 0 ? vec4(clock, swell, kick, since)
              : texel == 1 ? vec4(now, floorLevel, ceiling, drum)
                           : vec4(whole, gap, 0.0, 0.0);
}
