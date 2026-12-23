// Keeps what orb_song.glsl reads: put into a Buffer A after it, which then
// calls songStep for each of its texels. iChannel0 is the sound.
//
// Written for this application, GPL as the rest of it. The measuring is that
// of stage_sim.glsl, which says why each step is there: a bar goes by how loud
// its own band has been lately rather than by a fixed level, so a quiet song
// moves an orb as a loud one does and the treble as well as the bass.

const float SONG_LOW_HZ = 40.0;
const float SONG_HIGH_HZ = 14000.0;

// Below this a band is silence, or hiss: no part of the music.
const float SONG_SILENCE = 0.10;

float towards(float from, float to, float dt, float seconds) {
    return from + (to - from) * (1.0 - exp(-dt / seconds));
}

float heardAt(float hz) {
    return textureLod(iChannel0, vec2(hz / 22050.0, 0.25), 0.0).x;
}

// The time since the last frame, a sixtieth when the song's clock stands, so
// that what is on the screen settles as the sound dies instead of stopping
// dead.
float songTime() {
    return iTimeDelta > 0.0 ? clamp(iTimeDelta, 0.001, 0.05) : 0.0167;
}

// The first frame, or the first at a new size: nothing is kept yet.
bool songFresh() {
    return iFrame < 2 || songTexel(4, 0).w < 0.5;
}

float songDrum() {
    return max(lw_drums.x, lw_drums.w * 0.92);
}

// Whether a kick, or a snare, lands on this very frame.
bool songKicks() {
    return !songFresh() && songDrum() > 0.5 && songTexel(1, 0).w <= 0.5;
}

bool songSnares() {
    return !songFresh() && lw_drums.y > 0.5 && songTexel(4, 0).z <= 0.5;
}

vec4 songBarNext(int which, float dt, bool fresh) {
    float lo = SONG_LOW_HZ * pow(SONG_HIGH_HZ / SONG_LOW_HZ, pow(float(which) / 64.0, 0.80));
    float hi = SONG_LOW_HZ * pow(SONG_HIGH_HZ / SONG_LOW_HZ, pow(float(which + 1) / 64.0, 0.80));
    float raw = 0.0;
    for (int i = 0; i < 4; ++i) {
        raw = max(raw, heardAt(mix(lo, hi, (float(i) + 0.5) / 4.0)));
    }
    if (fresh) return vec4(0.0, 0.0, max(raw, 0.35), raw);

    vec4 b = songBar(which);
    float round_ = 0.0;
    for (int i = -5; i <= 5; ++i) round_ += songBar(clamp(which + i, 0, SONG_BARS - 1)).w;
    float apart = clamp(raw - round_ / 11.0, -0.30, 0.30);

    float loudest = max(raw, 0.30 + (b.z - 0.30) * exp(-dt / 8.0));
    float usual = towards(songTexel(which % SONG_WIDE, 5 + which / SONG_WIDE).x, raw, dt, 0.9);

    float within = clamp((raw + apart * 0.9 - (loudest - 0.45)) / 0.49, 0.0, 1.0);
    float target = pow(within, 1.6) * (0.40 + 0.60 * smoothstep(0.30, 0.95, loudest)) * 0.62;
    target += clamp((raw - usual) * mix(5.0, 2.6, sqrt(float(which) / 64.0)), -0.20, 0.42);
    target *= smoothstep(SONG_SILENCE, SONG_SILENCE + 0.14, raw);
    target += clamp((raw - b.w) * 3.0, 0.0, 0.25) * smoothstep(0.2, 0.5, raw);
    float low = 1.0 - smoothstep(4.0, 17.0, float(which));
    target *= mix(1.0, 0.56 + 0.52 * exp(-songTexel(0, 0).w / 0.20), low);

    float beside = 0.5 * (songBar(max(which - 1, 0)).x + songBar(min(which + 1, SONG_BARS - 1)).x);
    target = clamp(mix(target, beside, 0.24), 0.0, 1.0);

    float tall = target > b.x ? towards(b.x, target, dt, 0.022) : towards(b.x, target, dt, 0.115);
    return vec4(tall, max(tall, towards(b.y, tall, dt, 0.42)), loudest, raw);
}

float songBandNext(int from, int to) {
    float sum = 0.0;
    for (int i = from; i < to; ++i) sum += songBar(i).x;
    return sum / float(to - from);
}

float songLoudness() {
    float sum = 0.0;
    for (int i = 0; i < 16; ++i) {
        float x = 0.002 + 0.33 * pow((float(i) + 0.5) / 16.0, 2.0);
        sum += textureLod(iChannel0, vec2(x, 0.25), 0.0).x;
    }
    return sum / 16.0;
}

vec4 songNext(ivec2 at, float dt, bool fresh) {
    if (at.y >= 5) {
        int which = at.x + SONG_WIDE * (at.y - 5);
        float raw = songBar(which).w;
        return vec4(fresh ? raw : towards(songTexel(at.x, at.y).x, raw, dt, 0.9), 0.0, 0.0, 0.0);
    }
    if (at.y >= 1) return songBarNext(at.x + SONG_WIDE * (at.y - 1), dt, fresh);

    vec4 a = songTexel(0, 0);
    vec4 b = songTexel(1, 0);
    vec4 c = songTexel(2, 0);
    vec4 e = songTexel(4, 0);
    if (at.x == 3) {
        return fresh ? vec4(0.0)
                     : vec4(songBandNext(0, 12), songBandNext(12, 30), songBandNext(30, 48),
                            songBandNext(48, 64));
    }
    if (at.x == 4) {
        return fresh ? vec4(0.0, 0.0, 0.0, 1.0)
                     : vec4(mod(e.x + (songKicks() ? 1.0 : 0.0), 1000.0),
                            mod(e.y + (songSnares() ? 1.0 : 0.0), 1000.0), lw_drums.y, 1.0);
    }

    float heard = songLoudness();
    float drum = songDrum();
    if (fresh) {
        return at.x == 0 ? vec4(0.0, 0.0, 0.0, 10.0)
             : at.x == 1 ? vec4(heard, 1.0, 0.0, 0.0)
             : at.x == 2 ? vec4(0.0, 10.0, 0.0, 0.0)
                         : vec4(0.0);
    }

    // How loud the song is against its own quiet and loud parts of the last
    // minute or so.
    float now = mix(b.x, heard, 1.0 - exp(-dt / 0.12));
    float quietest = b.y;
    float loudest = b.z;
    if (now > SONG_SILENCE) {
        if (loudest < quietest) {
            quietest = now;
            loudest = now;
        }
        quietest = now < quietest ? now : towards(quietest, now, dt, 45.0);
        loudest = now > loudest ? now : towards(loudest, now, dt, 90.0);
    }
    float spread = max(loudest - quietest, 0.06);
    float loud = loudest < quietest ? 0.5 : clamp((now - quietest) / spread, 0.0, 1.0);
    loud *= smoothstep(SONG_SILENCE * 0.5, SONG_SILENCE * 1.5, now);
    float swell = mix(a.y, loud, 1.0 - exp(-dt / 0.5));

    bool hit = songKicks();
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

    return at.x == 0 ? vec4(clock, swell, kick, since)
         : at.x == 1 ? vec4(now, quietest, loudest, drum)
         : at.x == 2 ? vec4(whole, hit ? a.w : c.y, max(lw_drums.z, c.z * exp(-dt / 0.10)),
                            max(lw_drums.y, c.w * exp(-dt / 0.18)))
                     : vec4(0.0);
}

// Whether this texel is the song's, and if so what is to be kept in it.
bool songStep(vec2 fragCoord, float dt, bool fresh, out vec4 kept) {
    ivec2 at = ivec2(fragCoord) - ivec2(0, SONG_ROW);
    kept = vec4(0.0);
    if (at.y < 0 || at.y >= SONG_ROWS || at.x >= SONG_WIDE) return false;
    vec4 next = songNext(at, dt, fresh);
    kept = vec4(next.xy, -1.0 - next.z, next.w);
    return true;
}
