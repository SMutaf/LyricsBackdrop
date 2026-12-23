// Sound Sea: Buffer A of the theme. The points of the sea, and what they
// have heard.
//
// Written for this application, GPL as the rest of it. The buffer is 192
// texels square, read as one long row. The first thirty-six thousand are
// points, a hundred and twenty rows of three hundred running to the horizon.
// A row is made at the front with the sound as it is then, the bass in the
// middle and the treble out to both sides, and from there it only goes away:
// each point keeps the height it was made with, so what is seen from front to
// back is the last few seconds of the song. When it has gone as far as there
// is to go, it is made again at the front.
//
//   a point:  xy  where it is, a share of the screen across and up
//             z   its radius in sixteenths of a pixel, a whole number, and
//                 after the point how strong it is: see shadertoy_dots.vert
//             w   how high it stands, nought to about one
//   and from 36000 on, none of them drawn, since their z is below nought:
//     0 to 63: a band of the spectrum:  x how tall it is now, y how loud it
//              was last frame, w how loud it has been this last second, and in z the
//              loudest it has lately been
//     64: x the rows' clock, y how far into its loud part the song is, w
//         seconds since the last kick
//     65: x the level now, y the quietest and w the loudest it has lately been
//     66: x the kick as it was last frame, y seconds between the last two,
//         w one once anything has been kept
//     67 to 70: four colours of the cover, light to dark, linear, in x, y, w
//
// A kick is a swell that runs from the front to the horizon, faster than the
// rows do, lifting and lighting every one it passes under.
//
// iChannel0 is the sound, iChannel1 this buffer as it was last frame,
// iChannel2 the picture the dots are drawn into, for the shape of the screen,
// iChannel3 the cover.

const int ACROSS = 192;
const int FIRST = 36000;
const int ROWS = 120;
const int COLUMNS = 300;

// How many rows are made a second, and how much faster a swell goes.
const float ROWS_A_SECOND = 17.0;
const float SWELL_ROWS_A_SECOND = 66.0;

const int BARS = 64;
const float LOW_HZ = 40.0;
const float HIGH_HZ = 14000.0;

// Below this a band is silence, or hiss: no part of the music.
const float SILENCE = 0.10;

vec4 was(int texel) {
    return texelFetch(iChannel1, ivec2(texel % ACROSS, texel / ACROSS), 0);
}

vec4 spareWas(int which) {
    return was(FIRST + which);
}

float heardAt(float hz) {
    return textureLod(iChannel0, vec2(hz / 22050.0, 0.25), 0.0).x;
}

float towards(float from, float to, float dt, float seconds) {
    return from + (to - from) * (1.0 - exp(-dt / seconds));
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

// As stage_sim.glsl has them.
vec4 bar(int which, float dt, bool fresh) {
    // Octaves, but quicker through the lowest two, where the analyser has
    // only a few places to tell apart and the bars would all say the same.
    float lo = LOW_HZ * pow(HIGH_HZ / LOW_HZ, pow(float(which) / float(BARS), 0.80));
    float hi = LOW_HZ * pow(HIGH_HZ / LOW_HZ, pow(float(which + 1) / float(BARS), 0.80));
    float raw = 0.0;
    for (int i = 0; i < 4; ++i) {
        raw = max(raw, heardAt(mix(lo, hi, (float(i) + 0.5) / 4.0)));
    }
    if (fresh) return vec4(0.0, raw, -1.0 - max(raw, 0.35), raw);

    vec4 b = spareWas(which);
    // How far it stands out from the bands either side, as they were.
    float round_ = 0.0;
    for (int i = -5; i <= 5; ++i) round_ += spareWas(clamp(which + i, 0, BARS - 1)).y;
    float apart = clamp(raw - round_ / 11.0, -0.30, 0.30);

    // The loudest it has lately been: at once up, and down over eight
    // seconds, never so far down that hiss is taken for music.
    float loudest = max(raw, 0.30 + (-b.z - 1.0 - 0.30) * exp(-dt / 8.0));
    float usual = towards(b.w, raw, dt, 0.9);

    // The top of the analyser's window is where music is; what a band does
    // below that is its tail. A band with little in it even at its loudest
    // stands lower, so the row keeps the shape of the song.
    float within = clamp((raw + apart * 0.9 - (loudest - 0.45)) / 0.49, 0.0, 1.0);
    float target = pow(within, 1.6) * (0.40 + 0.60 * smoothstep(0.30, 0.95, loudest)) * 0.62;
    // The bass is near the top of the window all the time, so what it does
    // there is made the most of.
    target += clamp((raw - usual) * mix(5.0, 2.6, sqrt(float(which) / float(BARS))), -0.20, 0.42);
    target *= smoothstep(SILENCE, SILENCE + 0.14, raw);
    target += clamp((raw - b.y) * 3.0, 0.0, 0.25) * smoothstep(0.2, 0.5, raw);
    // A held bass note fills these bands whatever the drum does, so the
    // lowest are also told of the drum itself, which the application hears
    // apart from the note.
    float low = 1.0 - smoothstep(4.0, 17.0, float(which));
    target *= mix(1.0, 0.56 + 0.52 * exp(-spareWas(64).w / 0.20), low);

    // And a little of the bars either side, so a row of them is a line.
    float beside = 0.5 * (spareWas(max(which - 1, 0)).x + spareWas(min(which + 1, BARS - 1)).x);
    target = clamp(mix(target, beside, 0.24), 0.0, 1.0);
    float tall = target > b.x ? towards(b.x, target, dt, 0.022) : towards(b.x, target, dt, 0.115);
    return vec4(tall, raw, -1.0 - loudest, usual);
}

float barsAt(float place) {
    float at = clamp(place, 0.0, 1.0) * 62.0;
    int i = int(at);
    return mix(spareWas(i).x, spareWas(i + 1).x, smoothstep(0.0, 1.0, at - float(i)));
}

// How high the sea stands across the front now: the sound, over a slow swell
// of its own that is all there is when nothing plays. The two sides hear the
// same, each a little differently, so it is a sea and not a pattern folded in
// half.
float frontAt(float u, float time) {
    float side = u < 0.0 ? 1.0 : 0.0;
    float out_ = abs(u) / 1.62;
    float place = pow(clamp(out_, 0.0, 1.0), mix(1.05, 1.28, side)) + 0.020 * sin(u * 3.1 + time * 0.6);
    float heard = 0.0;
    for (int i = -3; i <= 3; ++i) heard += barsAt(abs(place + float(i) * 0.020)) * (4.0 - abs(float(i))) / 16.0;
    heard *= (1.0 - smoothstep(0.86, 1.10, out_)) * mix(1.0, 0.78, smoothstep(0.15, 0.7, out_));
    float idle = 0.075 + 0.045 * sin(u * 6.8 + time * 0.9) + 0.030 * sin(u * 14.0 - time * 1.7)
                 + 0.025 * sin(u * 2.3 + time * 0.5);
    return max(heard + idle * (1.0 - 0.5 * heard), 0.0);
}

// The rows' clock after this frame, the same for every texel that asks.
float clockAfter(float before, float swell) {
    return before + clamp(iTimeDelta, 0.0, 0.1) * ROWS_A_SECOND * (0.90 + 0.25 * swell);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    ivec2 at = ivec2(fragCoord);
    int which = at.y * ACROSS + at.x;

    float dt = iTimeDelta > 0.0 ? clamp(iTimeDelta, 0.001, 0.05) : 0.0167;
    vec4 mark = spareWas(66);
    bool fresh = iFrame < 2 || mark.w < 0.5;
    vec4 state = spareWas(64);
    float before = fresh ? 0.0 : state.x;
    float clock = clockAfter(before, state.y);

    if (which >= FIRST) {
        int spare = which - FIRST;
        fragColor = vec4(0.0, 0.0, -1.0, 0.0);
        if (spare < BARS) {
            fragColor = bar(spare, dt, fresh);
            return;
        }
        if (spare >= 67 && spare < 71) {
            vec3 wanted = toLinear(coverColour(spare - 67));
            vec4 held = spareWas(spare);
            vec3 c = fresh ? wanted : mix(vec3(held.x, held.y, held.w), wanted, 1.0 - exp(-dt / 0.35));
            fragColor = vec4(c.r, c.g, -1.0, c.b);
            return;
        }
        if (spare > 66) return;

        float heard = loudness();
        float drum = max(lw_drums.x, lw_drums.w * 0.92);
        if (fresh) {
            fragColor = spare == 64 ? vec4(0.0, 0.0, -1.0, 10.0)
                      : spare == 65 ? vec4(heard, 1.0, -1.0, 0.0)
                                    : vec4(0.0, 10.0, -1.0, 1.0);
            return;
        }

        vec4 b = spareWas(65);
        float now = mix(b.x, heard, 1.0 - exp(-dt / 0.12));
        float quietest = b.y;
        float loudest = b.w;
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
        bool hit = drum > 0.5 && mark.x <= 0.5;
        float since = hit ? 0.0 : min(state.w + dt, 10.0);

        // A whole number of seas before it starts again, so no row is lost.
        float turned = clock >= 12000.0 ? clock - 12000.0 : clock;
        fragColor = spare == 64 ? vec4(turned, mix(state.y, loud, 1.0 - exp(-dt / 0.5)), -1.0, since)
                  : spare == 65 ? vec4(now, quietest, -1.0, loudest)
                                : vec4(drum, hit ? state.w : mark.y, -1.0, 1.0);
        return;
    }

    int row = which / COLUMNS;
    int column = which % COLUMNS;
    float u = (float(column) / float(COLUMNS - 1) * 2.0 - 1.0) * 3.2;

    // How many rows ago this one was made.
    float age = mod(clock - float(row), float(ROWS));
    vec4 point = was(which);
    float high = point.w;
    if (fresh) {
        high = frontAt(u, iTime - age / ROWS_A_SECOND);
    } else if (age <= clock - before + 1e-4) {
        high = frontAt(u, iTime);
    } else if (age < 9.0) {
        // The first rows still move with the sound, so the front of the sea
        // is the sound now and not a row of it at a time.
        high = mix(high, frontAt(u, iTime), 0.50 * (1.0 - age / 9.0));
    }
    if (iTimeDelta <= 0.0 && !fresh) {
        // The song has stopped: the sea goes down where it stands.
        high = mix(high, 0.075 + 0.045 * sin(u * 6.8 + age * 0.05), 0.035);
    }

    // The swells of the last two kicks.
    float strength = 0.5 + 0.5 * state.y;
    float first = (age - state.w * SWELL_ROWS_A_SECOND) / 5.0;
    float second = (age - (state.w + mark.y) * SWELL_ROWS_A_SECOND) / 5.0;
    float swell = strength * (exp(-first * first) * exp(-state.w * 0.8)
                              + exp(-second * second) * exp(-(state.w + mark.y) * 0.8));
    swell *= exp(-u * u * 0.22);

    // Where it is on a screen 1080 tall, the horizon 600 down it. The first
    // rows are below the screen, so that lifted by the sound they reach up
    // into it and the sea has no edge to be seen.
    float depth = 0.70 + age * 0.055 + age * age * 0.00062;
    float near = 1.0 / depth;
    vec2 screen = iChannelResolution[2].xy;
    float unit = screen.y / 1080.0;
    float wide = screen.x / unit;
    float x = wide * 0.5 + u * 1010.0 * near * max(1.0, wide / 1920.0);
    float lifted = high + swell * (0.085 + 0.10 * high);

    // The very first rows are held down, so that however loud it is the edge
    // of the sea stays below the screen.
    lifted *= mix(0.50, 1.0, smoothstep(0.0, 8.0, age));
    float y = 600.0 + 528.0 * near - lifted * 285.0 * pow(near, 0.72);

    float e = min(high * 1.08, 1.0);
    float front = max(1.0 - age / 8.0, 0.0);
    float fog = pow(max(1.0 - age / float(ROWS), 0.0), 0.9);
    float radius = (0.85 + 3.1 * min(near, 1.1)) * (0.62 + 0.75 * e) * (1.0 + 0.25 * front) * 0.74 * unit;
    float strong = min(1.0, (0.30 + 0.85 * e + 0.55 * swell) * fog) * (1.0 - 0.45 * front) * smoothstep(0.0, 1.2, age);

    bool seen = x > -20.0 && x < wide + 20.0 && strong > 0.01;
    float packed_ = max(floor(radius * 16.0), 1.0) + clamp(strong, 0.01, 0.98);
    fragColor = vec4(x / wide, 1.0 - y / 1080.0, seen ? packed_ : -1.0, high);
}
