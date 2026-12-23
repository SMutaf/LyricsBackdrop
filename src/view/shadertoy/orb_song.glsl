// What the song is doing, as the orb's looks read it. Put into them where they
// say #include "orb_song.glsl", after they have said which channel it is kept
// in (SONG_FROM) and from which row on (SONG_ROW).
//
// Written for this application, GPL as the rest of it. Kept by
// orb_song_sim.glsl, sixteen texels wide so that it fits the smallest picture
// of an orb there is:
//
//   row 0
//     texel 0: x  a clock, the part of a second: steady, faster in the loud
//                 part of the song and with a surge on every kick
//              y  how far into its loud part the song is, nought to one
//              z  a kick, at once on the beat and fading over a beat
//              w  seconds since the last kick
//     texel 1: x  the level now   y  the quietest and   z  the loudest it has
//                 lately been     w  the kick as it was last frame
//     texel 2: x  the clock's whole seconds, up to half an hour
//              y  seconds between the last two kicks
//              z  the hi-hat and   w  the snare, fading over a tenth or two
//     texel 3: the bass, the low middle, the presence and the air, each
//              against how loud it has itself been lately
//     texel 4: x  how many kicks there have been and   y  how many snares,
//                 each up to 1000   z  the snare as it was last frame
//              w  one once anything has been kept
//   rows 1 to 4: sixty-four bars, 40 Hz to 14 kHz
//     x  how tall the bar is, nought to one
//     y  the same, falling slowly
//     z  the loudest the band has lately been
//     w  the band as it was last frame
//   rows 5 to 8: x  how loud each band has been this last second or so
//
// Every z is kept below nought, as less one less itself, which a buffer of
// particles needs of a texel that is not one: see shadertoy_dots.vert.

const int SONG_BARS = 64;
const int SONG_WIDE = 16;
const int SONG_ROWS = 9;

vec4 songTexel(int x, int y) {
    vec4 t = texelFetch(SONG_FROM, ivec2(x, SONG_ROW + y), 0);
    return vec4(t.xy, -1.0 - t.z, t.w);
}

vec4 songBar(int bar) {
    return songTexel(bar % SONG_WIDE, 1 + bar / SONG_WIDE);
}

// A bar between two: how tall it is there, nought at the bass to one.
float barAt(float place) {
    float at = clamp(place, 0.0, 1.0) * 62.999;
    int i = int(at);
    return mix(songBar(i).x, songBar(min(i + 1, SONG_BARS - 1)).x, smoothstep(0.0, 1.0, at - float(i)));
}

float songClock() {
    return songTexel(0, 0).x + songTexel(2, 0).x;
}
