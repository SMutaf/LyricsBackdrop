// Spiral Galaxy: Buffer A of the theme. The galaxy itself, face on and worked
// out once, and along the bottom what the music is doing.
//
// Written for this application, GPL as the rest of it. The clouds of a galaxy
// are layers of noise, some forty readings of it to a pixel, which is far too
// much to do again for every picture; but they do not change, only turn. So
// they are worked out the first time this runs, and after any change of size,
// and from then on every picture only copies them from the one before. The
// theme's own shader (spiral.glsl) tilts, turns and lights what is kept here.
//
//   rows 0 to 2: the song, its bars and the cover's colours, as
//     stage_sim.glsl has them; and in row 0 from texel 32 on, how loud each
//     band has been this last second or so
//   row 3: texel 0 says for what size the galaxy was worked out
//   rows 4 and up: the galaxy, REACH the length of an arm from its middle
//     r  how much light there is: the arms and the disc under them
//     g  how much dust is in front of it
//     b  how far into an arm this is, for the stars that are born there
//     a  where between the two colours of the arms its light is
//
// iChannel0 is the sound, iChannel1 this buffer as it was last frame,
// iChannel3 the cover.

const int BARS = 64;
const float LOW_HZ = 40.0;
const float HIGH_HZ = 14000.0;

// Below this a band is silence, or hiss: no part of the music.
const float SILENCE = 0.10;

vec4 was(int x, int y) {
    return texelFetch(iChannel1, ivec2(x, y), 0);
}

vec4 barWas(int bar) {
    return was(bar % 32, 1 + bar / 32);
}

float usualWas(int bar) {
    return was(32 + bar, 0).x;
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

// --- the galaxy ----------------------------------------------------------

const float HELD = 0.70;
const float REACH = 0.50;

float cloudHash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

float smoothNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = p - i;
    f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return mix(mix(cloudHash(i), cloudHash(i + vec2(1.0, 0.0)), f.x),
               mix(cloudHash(i + vec2(0.0, 1.0)), cloudHash(i + vec2(1.0, 1.0)), f.x), f.y);
}

float cloud(vec2 p) {
    float sum = 0.0;
    float share = 0.5;
    for (int i = 0; i < 6; ++i) {
        sum += share * smoothNoise(p);
        p = vec2(0.8 * p.x - 0.6 * p.y, 0.6 * p.x + 0.8 * p.y) * 2.02 + 7.3;
        share *= 0.5;
    }
    return sum;
}

vec4 galaxyAt(vec2 d) {
    float r = length(d);
    float x = r / REACH;
    if (x > 1.40) return vec4(0.0);

    vec2 q = d * 5.2;
    float broad = cloud(q + 2.0);
    float torn = cloud(q * 1.7 + broad * 2.4 + 9.0);
    float fine = cloud(q * 4.3 + torn * 3.1);

    // Two arms, and two fainter ones between them.
    float phase = 2.0 * atan(d.y, d.x) - 6.2 * log(max(r, 0.012)) + (broad - 0.5) * 2.3;
    float arm = pow(0.5 + 0.5 * cos(phase), 1.9);
    float lesser = pow(0.5 + 0.5 * cos(phase * 2.0 + 1.1), 3.0) * 0.32;
    float dust = pow(0.5 + 0.5 * cos(phase + 1.35), 4.0) * smoothstep(0.06, 0.22, x) * (0.5 + 0.9 * torn);

    float wide = (x - 0.46) / 0.36;
    float disc = exp(-x * 2.7) * 1.35 + 0.42 * exp(-wide * wide);
    float edge = 1.0 - smoothstep(0.42, 1.18, x + (torn - 0.5) * 0.42);
    float clouds = 0.30 + 1.9 * torn * torn * (0.45 + 1.1 * fine);

    return vec4(disc * edge * (arm * 1.15 + lesser + 0.13) * clouds,
                clamp(dust * 1.1, 0.0, 0.86) * (1.0 - smoothstep(0.5, 1.05, x)),
                arm * edge,
                smoothstep(0.12, 0.78, x + broad * 0.32 - 0.15));
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    ivec2 at = ivec2(fragCoord);
    fragColor = vec4(0.0);

    // The size it was worked out for, told apart from no size at all.
    float mine = iResolution.x + iResolution.y * 0.25;
    if (at.y >= 3) {
        if (at.y == 3) {
            fragColor = at.x == 0 ? vec4(mine, 0.0, 0.0, 0.0) : vec4(0.0);
            return;
        }
        if (iFrame >= 2 && abs(was(0, 3).x - mine) < 0.5) {
            fragColor = was(at.x, at.y);
            return;
        }
        vec2 uv = vec2(fragCoord.x / iResolution.x, (fragCoord.y - 5.0) / (iResolution.y - 6.0));
        fragColor = galaxyAt((uv - 0.5) * 2.0 * HELD);
        return;
    }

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

    if (at.y == 0 && at.x >= 32) {
        if (at.x >= 32 + BARS) return;
        float raw = barWas(at.x - 32).w;
        fragColor = vec4(fresh ? raw : towards(was(at.x, 0).x, raw, dt, 0.9), 0.0, 0.0, 0.0);
        return;
    }
    if (at.x > 31) return;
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
