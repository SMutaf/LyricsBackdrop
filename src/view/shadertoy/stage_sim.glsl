// What the music is doing and what colours the cover has, kept from frame to
// frame: Buffer A of the Cover Lens, Silk and Block Heart themes.
//
// Written for this application, GPL as the rest of it. The three draw very
// different things, but each needs the same of a song, so it is worked out
// once here, small, and read by all of them:
//
//   row 0
//     texel 0: x  the flow's clock, the part of a second: steady, faster in
//                 the loud part of the song and with a surge on every kick
//              y  how far into its loud part the song is, nought to one
//              z  a kick, at once on the beat and fading over a beat
//              w  seconds since the last kick
//     texel 1: x  the level now   y  the quietest and   z  the loudest it
//                 has lately been   w  the kick as it was last frame
//     texel 2: x  the clock's whole seconds, up to half an hour, apart
//                 because half a float cannot count frames past a few
//              y  seconds between the last two kicks
//              z  the hi-hat and   w  the snare, fading over a tenth or two
//     texel 3: the bass, the low middle, the presence and the air, each
//              against how loud it has itself been lately
//     texels 4 to 7: four colours of the cover, light to dark, linear
//   rows 1 and 2: sixty-four bars, thirty-two a row, 40 Hz to 14 kHz
//     x  how tall the bar is, nought to one
//     y  how tall it was a moment ago: the same, falling slowly
//     z  the loudest the band has lately been
//     w  the band as it was last frame, to see it struck
//   rows 3 to 23: the heart's keys, 15 by 13 with four round them
//     x  how far the key stands out, below nought where there is none
//     y  where it is going: how fast it moves
//     w  how much of the heart is round here, for its shadow
//   rows 24 and 25: x  how loud each band has been this last second or so
//
// A bar is measured against how loud its own band has been lately rather
// than against a fixed level, so a quiet song fills the row as a loud one
// does and the treble dances as well as the bass. Three things are then made
// more of, because the analyser's own smoothing takes the edge off them: what
// stands out from the bands either side, so a note is a peak and not part of a
// wall; what is louder than the band has been this last second, so the row
// answers the beat; and the moment a band rises.
//
// iChannel0 is the sound, iChannel1 this buffer as it was last frame,
// iChannel3 the cover.

const int BARS = 64;
const float LOW_HZ = 40.0;
const float HIGH_HZ = 14000.0;

const int KEYS_ACROSS = 15;
const int KEYS_DOWN = 13;
const int ROUND = 4;

// The heart: how thick it is under each key, from the top left; nought for
// no key.
const float HEART[195] = float[195](
    0.000, 0.000, 1.616, 1.620, 1.656, 0.000, 0.000, 0.000, 0.000, 0.000, 1.656, 1.620, 1.616, 0.000, 0.000,
    0.000, 1.616, 1.842, 2.181, 2.135, 2.035, 0.000, 0.000, 0.000, 2.035, 2.135, 2.181, 1.842, 1.616, 0.000,
    1.616, 1.838, 2.255, 2.738, 2.578, 2.006, 1.676, 0.000, 1.676, 2.006, 2.578, 2.738, 2.255, 1.838, 1.616,
    1.616, 2.112, 2.622, 3.074, 2.546, 2.206, 1.837, 1.616, 1.837, 2.206, 2.546, 3.074, 2.622, 2.112, 1.616,
    1.616, 2.141, 2.758, 2.948, 2.690, 2.411, 2.193, 2.098, 2.193, 2.411, 2.690, 2.948, 2.758, 2.141, 1.616,
    1.617, 1.904, 2.590, 2.609, 2.672, 2.663, 2.523, 2.469, 2.523, 2.663, 2.672, 2.609, 2.590, 1.904, 1.617,
    0.000, 1.681, 2.228, 2.401, 2.420, 2.663, 2.817, 2.781, 2.817, 2.663, 2.420, 2.401, 2.228, 1.681, 0.000,
    0.000, 0.000, 1.943, 2.148, 2.230, 2.411, 2.663, 2.851, 2.663, 2.411, 2.230, 2.148, 1.943, 0.000, 0.000,
    0.000, 0.000, 0.000, 2.035, 2.016, 2.217, 2.413, 2.664, 2.413, 2.217, 2.016, 2.035, 0.000, 0.000, 0.000,
    0.000, 0.000, 0.000, 0.000, 2.029, 2.073, 2.297, 2.481, 2.297, 2.073, 2.029, 0.000, 0.000, 0.000, 0.000,
    0.000, 0.000, 0.000, 0.000, 0.000, 2.012, 2.252, 2.593, 2.252, 2.012, 0.000, 0.000, 0.000, 0.000, 0.000,
    0.000, 0.000, 0.000, 0.000, 0.000, 0.000, 1.774, 2.027, 1.774, 0.000, 0.000, 0.000, 0.000, 0.000, 0.000,
    0.000, 0.000, 0.000, 0.000, 0.000, 0.000, 0.000, 1.623, 0.000, 0.000, 0.000, 0.000, 0.000, 0.000, 0.000);

// Below this a band is silence, or hiss: no part of the music.
const float SILENCE = 0.10;

vec4 was(int x, int y) {
    return texelFetch(iChannel1, ivec2(x, y), 0);
}

vec4 barWas(int bar) {
    return was(bar % 32, 1 + bar / 32);
}

float usualWas(int bar) {
    return was(bar % 32, 24 + bar / 32).x;
}

float heardAt(float hz) {
    return textureLod(iChannel0, vec2(hz / 22050.0, 0.25), 0.0).x;
}

float towards(float from, float to, float dt, float seconds) {
    return from + (to - from) * (1.0 - exp(-dt / seconds));
}

float keyHash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

// The whole of the spectrum up to the cymbals, closer at the low end.
float loudness() {
    float sum = 0.0;
    for (int i = 0; i < 16; ++i) {
        float x = 0.002 + 0.33 * pow((float(i) + 0.5) / 16.0, 2.0);
        sum += textureLod(iChannel0, vec2(x, 0.25), 0.0).x;
    }
    return sum / 16.0;
}

// --- the colours ---------------------------------------------------------

// Four colours for whatever is drawn, light to dark: the cover's own, taken
// from its light parts, its middle and its dark ones, more from where it has
// a colour than from where it is grey, and then given a brightness each, so a
// dim cover still lights the scene and a white one does not wash it out.
vec3 toLinear(vec3 c) {
    return pow(max(c, 0.0), vec3(2.2));
}

vec3 dressed(vec3 colour, int which) {
    float top = max(colour.r, max(colour.g, colour.b));
    float low = min(colour.r, min(colour.g, colour.b));
    if (top < 0.004) return vec3(0.0);
    float strength = (top - low) / top;
    vec3 pure = colour / top;
    // Grey stays grey; a colour is made a little more of one, and more so
    // the darker its place in the row.
    float wanted = strength < 0.06 ? strength
                                   : clamp(strength * 1.12 + 0.06, 0.0, which == 0 ? 0.64 : 0.80);
    pure = strength > 0.001 ? vec3(1.0) - (vec3(1.0) - pure) * (wanted / strength) : pure;
    float bright = which == 0 ? 1.0 : which == 1 ? 0.98 : which == 2 ? 0.86 : 0.64;
    return pure * bright;
}

vec3 withoutACover(int which) {
    return which == 0   ? vec3(1.00, 0.72, 0.40)
           : which == 1 ? vec3(1.00, 0.36, 0.33)
           : which == 2 ? vec3(0.86, 0.20, 0.42)
                        : vec3(0.36, 0.17, 0.62);
}

vec3 coverColour(int which) {
    if (any(lessThan(lw_tint.rgb, vec3(0.99)))) {
        // One was chosen: lighter than it, itself, and two deeper.
        vec3 c = lw_tint.rgb;
        return which == 0 ? mix(c, vec3(1.0), 0.45) : which == 1 ? c : which == 2 ? c * 0.80 : c * 0.55;
    }

    float mean = 0.0;
    float square = 0.0;
    for (int i = 0; i < 100; ++i) {
        vec3 c = textureLod(iChannel3, (vec2(float(i % 10), float(i / 10)) + 0.5) / 10.0, 0.0).rgb;
        float l = dot(c, vec3(0.299, 0.587, 0.114));
        mean += l;
        square += l * l;
    }
    mean /= 100.0;
    if (mean < 0.004) return withoutACover(which);
    float spread = max(sqrt(max(square / 100.0 - mean * mean, 0.0)), 0.03);
    float at = mean + spread * (2.0 - 1.17 * float(which));

    vec3 sum = vec3(0.0);
    float weights = 1e-5;
    for (int i = 0; i < 100; ++i) {
        vec3 c = textureLod(iChannel3, (vec2(float(i % 10), float(i / 10)) + 0.5) / 10.0, 0.0).rgb;
        float l = dot(c, vec3(0.299, 0.587, 0.114));
        float top = max(c.r, max(c.g, c.b));
        float colourful = top > 0.02 ? (top - min(c.r, min(c.g, c.b))) / top : 0.0;
        float near = (l - at) / (spread * 0.60);
        float w = (exp(-near * near) + 0.002) * (0.06 + colourful * colourful) * (0.15 + top);
        sum += c * w;
        weights += w;
    }
    return dressed(sum / weights, which);
}

// --- the bars ------------------------------------------------------------

vec4 bar(int which, float dt, bool fresh) {
    // Octaves, but quicker through the lowest two, where the analyser has
    // only a few places to tell apart and the bars would all say the same.
    float lo = LOW_HZ * pow(HIGH_HZ / LOW_HZ, pow(float(which) / float(BARS), 0.80));
    float hi = LOW_HZ * pow(HIGH_HZ / LOW_HZ, pow(float(which + 1) / float(BARS), 0.80));
    float raw = 0.0;
    for (int i = 0; i < 4; ++i) {
        raw = max(raw, heardAt(mix(lo, hi, (float(i) + 0.5) / 4.0)));
    }
    if (fresh) return vec4(0.0, 0.0, max(raw, 0.35), raw);

    vec4 b = barWas(which);

    // How far it stands out from the bands either side, as they were.
    float round_ = 0.0;
    for (int i = -5; i <= 5; ++i) round_ += barWas(clamp(which + i, 0, BARS - 1)).w;
    float apart = clamp(raw - round_ / 11.0, -0.30, 0.30);

    // The loudest it has lately been: at once up, and down over eight
    // seconds, never so far down that hiss is taken for music.
    float loudest = max(raw, 0.30 + (b.z - 0.30) * exp(-dt / 8.0));
    float usual = towards(usualWas(which), raw, dt, 0.9);

    // The top of the analyser's window is where music is; what a band does
    // below that is its tail. A band with little in it even at its loudest
    // stands lower, so the row keeps the shape of the song.
    float within = clamp((raw + apart * 0.9 - (loudest - 0.45)) / 0.49, 0.0, 1.0);
    float target = pow(within, 1.6) * (0.40 + 0.60 * smoothstep(0.30, 0.95, loudest)) * 0.62;
    // The bass is near the top of the window all the time, so what it does
    // there is made the most of.
    target += clamp((raw - usual) * mix(5.0, 2.6, sqrt(float(which) / float(BARS))), -0.20, 0.42);
    target *= smoothstep(SILENCE, SILENCE + 0.14, raw);
    target += clamp((raw - b.w) * 3.0, 0.0, 0.25) * smoothstep(0.2, 0.5, raw);
    // A held bass note fills these bands whatever the drum does, so the
    // lowest are also told of the drum itself, which the application hears
    // apart from the note.
    float low = 1.0 - smoothstep(4.0, 17.0, float(which));
    target *= mix(1.0, 0.56 + 0.52 * exp(-was(0, 0).w / 0.20), low);

    // And a little of the bars either side, so a row of them is a line.
    float beside = 0.5 * (barWas(max(which - 1, 0)).x + barWas(min(which + 1, BARS - 1)).x);
    target = clamp(mix(target, beside, 0.24), 0.0, 1.0);

    // Up almost at once, down as a thing falls.
    float tall = target > b.x ? towards(b.x, target, dt, 0.022) : towards(b.x, target, dt, 0.115);
    float then = max(tall, towards(b.y, tall, dt, 0.42));
    return vec4(tall, then, loudest, raw);
}

float bandWas(int from, int to) {
    float sum = 0.0;
    for (int i = from; i < to; ++i) sum += barWas(i).x;
    return sum / float(to - from);
}

// --- the heart's keys ----------------------------------------------------

float thickness(ivec2 key) {
    if (key.x < 0 || key.x >= KEYS_ACROSS || key.y < 0 || key.y >= KEYS_DOWN) return 0.0;
    return HEART[key.y * KEYS_ACROSS + key.x];
}

vec4 keyAt(ivec2 at, float dt, bool fresh, float since, float gap, float struck) {
    ivec2 key = at - ivec2(ROUND);
    float thick = thickness(key);

    // How much of the heart is round here, softly, for the shadow it throws.
    float near = 0.0;
    float all = 0.0;
    for (int y = -2; y <= 2; ++y) {
        for (int x = -2; x <= 2; ++x) {
            float w = exp(-float(x * x + y * y) / 3.4);
            near += thickness(key + ivec2(x, y)) > 0.0 ? w : 0.0;
            all += w;
        }
    }
    near /= all;
    if (thick <= 0.0) return vec4(-1.0, 0.0, 0.0, near);

    // Its middle hears the bass and its edge the treble, each key a little
    // apart from its neighbours; and a kick runs out through it as a ring.
    vec2 from = vec2(key) - vec2(7.0, 5.2);
    float far = length(from * vec2(1.0, 1.08));
    float jitter = keyHash(vec2(key) + 3.0) - 0.5;
    float place = clamp(far / 9.2 + jitter * 0.20, 0.0, 1.0) * 63.0;
    float heard = mix(barWas(int(place)).x, barWas(min(int(place) + 1, 63)).x, fract(place));

    float ring = (far - since * 24.0) / 1.7;
    float before = (far - (since + gap) * 24.0) / 1.7;
    float wave = struck * (exp(-ring * ring) * exp(-since * 1.6) + exp(-before * before) * 0.5);

    float target = thick * 0.60 + heard * (1.55 + 0.5 * jitter) + wave * 0.85;
    if (fresh) return vec4(thick * 0.60, 0.0, 0.0, near);

    // On a spring, so it overshoots a little and settles, as a key does.
    vec4 k = was(at.x, at.y + 3);
    float speed = k.y;
    float out_ = k.x;
    for (int i = 0; i < 4; ++i) {
        float h = dt / 4.0;
        speed += ((target - out_) * 900.0 - speed * 38.0) * h;
        out_ += speed * h;
    }
    return vec4(clamp(out_, 0.2, 5.0), clamp(speed, -60.0, 60.0), 0.0, near);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    ivec2 at = ivec2(fragCoord);
    fragColor = vec4(0.0);
    if (at.y > 25 || at.x > 31) return;

    // A sixtieth of a second when the song's clock is stopped, so what is on
    // the screen settles as the sound dies away instead of stopping dead.
    float dt = iTimeDelta > 0.0 ? clamp(iTimeDelta, 0.001, 0.05) : 0.0167;

    // The first frame, or the first at a new size: nothing is kept yet, and
    // the colours are where that shows.
    vec4 kept = was(4, 0);
    bool fresh = iFrame < 2 || kept.a < 0.5;

    vec4 a = was(0, 0);
    vec4 b = was(1, 0);
    vec4 c = was(2, 0);

    if (at.y >= 24) {
        int which = at.x + 32 * (at.y - 24);
        float raw = barWas(which).w;
        fragColor = vec4(fresh ? raw : towards(was(at.x, at.y).x, raw, dt, 0.9), 0.0, 0.0, 0.0);
        return;
    }
    if (at.y >= 3) {
        if (at.x >= KEYS_ACROSS + 2 * ROUND) return;
        fragColor = keyAt(ivec2(at.x, at.y - 3), dt, fresh, a.w, c.y, 0.55 + 0.45 * a.y);
        return;
    }
    if (at.y >= 1) {
        fragColor = bar(at.x + 32 * (at.y - 1), dt, fresh);
        return;
    }
    if (at.x > 7) return;

    if (at.x >= 4) {
        vec3 wanted = toLinear(coverColour(at.x - 4));
        vec4 held = was(at.x, 0);
        fragColor = vec4(fresh ? wanted : mix(held.rgb, wanted, 1.0 - exp(-dt / 0.35)), 1.0);
        return;
    }
    if (at.x == 3) {
        // Not smoothed again: the bars are already.
        fragColor = vec4(bandWas(0, 12), bandWas(12, 30), bandWas(30, 48), bandWas(48, 64));
        return;
    }

    float heard = loudness();
    float drum = max(lw_drums.x, lw_drums.w * 0.92);

    if (fresh) {
        fragColor = at.x == 0 ? vec4(0.0, 0.0, 0.0, 10.0)
                  : at.x == 1 ? vec4(heard, 1.0, 0.0, 0.0)
                              : vec4(0.0, 10.0, 0.0, 0.0);
        return;
    }

    // As beat_state.glsl has it: how loud the song is against its own quiet
    // and loud parts of the last minute or so.
    float now = mix(b.x, heard, 1.0 - exp(-dt / 0.12));
    float quietest = b.y;
    float loudest = b.z;
    if (now > SILENCE) {
        if (loudest < quietest) {
            quietest = now;
            loudest = now;
        }
        quietest = now < quietest ? now : towards(quietest, now, dt, 45.0);
        loudest = now > loudest ? now : towards(loudest, now, dt, 90.0);
    }
    float spread = max(loudest - quietest, 0.06);
    float loud = loudest < quietest ? 0.5 : clamp((now - quietest) / spread, 0.0, 1.0);
    loud *= smoothstep(SILENCE * 0.5, SILENCE * 1.5, now);
    float swell = mix(a.y, loud, 1.0 - exp(-dt / 0.5));

    bool hit = drum > 0.5 && b.w <= 0.5;
    float since = hit ? 0.0 : min(a.w + dt, 10.0);
    float kick = max(drum, a.z * exp(-dt / 0.26));
    if (hit) kick = max(kick, 0.6 + 0.4 * drum);

    // Stopped with the song.
    float moved = clamp(iTimeDelta, 0.0, 0.1);
    float clock = a.x + moved * (0.55 + 0.7 * swell + 2.4 * kick * kick);
    float whole = c.x;
    if (clock >= 1.0) {
        clock -= 1.0;
        whole = mod(whole + 1.0, 1800.0);
    }

    fragColor = at.x == 0 ? vec4(clock, swell, kick, since)
              : at.x == 1 ? vec4(now, quietest, loudest, drum)
                          : vec4(whole,
                                 hit ? a.w : c.y,
                                 max(lw_drums.z, c.z * exp(-dt / 0.10)),
                                 max(lw_drums.y, c.w * exp(-dt / 0.18)));
}
