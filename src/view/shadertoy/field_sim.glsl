// Particle field: the particles. Buffer A of the Particle Field theme, run
// with the layer's particles setting, so every texel here is one particle:
// where it is in .xy, a share of the screen across and up, and how it is
// moving in .zw, in shares of the screen's height a second.
//
// Written for this application. The particles drift on a slow current --
// the curl of a noise field, which has no sources or sinks, so they spread
// into strands rather than clumping or leaving holes -- and the music puts
// energy into the field that takes a while to leave it: a few stirrers
// wander the screen, swirling what is near them with the bass and throwing
// it outwards on a kick, and since a particle keeps most of its speed from
// one frame to the next, the wake of a kick is still crossing the screen
// seconds after it. The particles on a slow current and a force left in the
// field that fades slowly are the idea of the Particle Field wallpaper in
// Lively's catalogue; curl noise as the current is the technique credited
// in THIRD_PARTY_NOTICES.md as curl-noise particles. No code from either.
//
// It answers the music in three ways, each a way the eye can follow:
// every kick sends a wave out across the whole screen that throws the
// particles before it outwards, so the beat is seen everywhere and not
// only near a stirrer; the current runs as fast as the song is far into
// its own loud part, nearly still in a quiet passage and rushing in a
// chorus; and the hi-hats make the particles shiver. The particles let go
// of what they were given in about half a second, so one beat is over
// before the next.
//
// What the music has been doing is kept in the first two texels, which
// are not particles: their places are put far off the screen, so the
// point drawn for each is never seen.
//
//   texel 0: x  ten, and how far the song is into its own loud part
//            y  ten, and the seconds since the last kick
//            z  a kick, at once on the beat and fading over a beat
//            w  the seconds between the last two kicks
//   texel 1: x  ten, and the level now
//            y  ten, and the quietest it has lately been
//            z  ten, and the loudest
//            w  the kick as it was last frame, to see it start
//
// The level against the song's own range is the idea credited for
// beat_state.glsl in THIRD_PARTY_NOTICES.md.
//
// iChannel0 is the sound; iChannel1 is this buffer last frame; iChannel2
// is last frame's points, whose size is the screen's.

const float PI = 3.14159265;

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

vec2 hash22(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.xx + p3.yz) * p3.zy);
}

// Gradient noise and how it slopes, at once: the slope is what the curl is
// made of, so it is worked out exactly rather than by asking the noise
// twice more.
vec3 noised(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    vec2 du = 30.0 * f * f * (f * (f - 2.0) + 1.0);

    vec2 ga = hash22(i + vec2(0.0, 0.0)) * 2.0 - 1.0;
    vec2 gb = hash22(i + vec2(1.0, 0.0)) * 2.0 - 1.0;
    vec2 gc = hash22(i + vec2(0.0, 1.0)) * 2.0 - 1.0;
    vec2 gd = hash22(i + vec2(1.0, 1.0)) * 2.0 - 1.0;

    float va = dot(ga, f - vec2(0.0, 0.0));
    float vb = dot(gb, f - vec2(1.0, 0.0));
    float vc = dot(gc, f - vec2(0.0, 1.0));
    float vd = dot(gd, f - vec2(1.0, 1.0));

    float value = va + u.x * (vb - va) + u.y * (vc - va) + u.x * u.y * (va - vb - vc + vd);
    vec2 slope = ga + u.x * (gb - ga) + u.y * (gc - ga) + u.x * u.y * (ga - gb - gc + gd) +
                 du * (u.yx * (va - vb - vc + vd) + vec2(vb, vc) - va);
    return vec3(value, slope);
}

// The current: two sizes of curling, the large one slow.
vec2 current(vec2 p, float t) {
    vec3 broad = noised(p * 1.3 + vec2(t * 0.03, -t * 0.02));
    vec3 fine = noised(p * 3.7 + vec2(-t * 0.05, t * 0.04) + 11.0);
    vec2 slope = broad.yz + 0.35 * fine.yz;
    return vec2(slope.y, -slope.x);
}

// Where the stirrers are: wandering slowly on paths that do not repeat
// for a long while, each its own way.
vec2 stirrer(int i, float t, float aspect) {
    float k = float(i);
    vec2 at = vec2(sin(t * (0.071 + 0.013 * k) + k * 2.1) * 0.62 * aspect,
                   sin(t * (0.053 + 0.017 * k) + k * 4.3) * 0.36);
    return at;
}

// Far enough off the screen that a texel kept for the state, read as a
// particle's place, is never drawn.
const float AWAY = 10.0;
const float SILENCE = 0.06;

float levelNow() {
    float sum = 0.0;
    for (int i = 0; i < 16; ++i) {
        float x = 0.002 + 0.33 * pow((float(i) + 0.5) / 16.0, 2.0);
        sum += texture(iChannel0, vec2(x, 0.25)).x;
    }
    return sum / 16.0;
}

float drumKick() {
    return lw_drums.x + lw_drums.y + lw_drums.z <= 0.0 ? lw_drums.w : lw_drums.x;
}

// The state, kept from frame to frame in the first two texels.
vec4 keepState(int texel, float dt) {
    vec4 a = texelFetch(iChannel1, ivec2(0, 0), 0) - vec4(AWAY, AWAY, 0.0, 0.0);
    vec4 b = texelFetch(iChannel1, ivec2(1, 0), 0) - vec4(AWAY, AWAY, AWAY, 0.0);
    float heard = levelNow();
    float drum = drumKick();

    if (iFrame < 2) {
        return texel == 0 ? vec4(AWAY + 0.5, AWAY + 10.0, 0.0, 10.0)
                          : vec4(AWAY + heard, AWAY + 1.0, AWAY, 0.0);
    }

    float now = mix(b.x, heard, 1.0 - exp(-dt / 0.12));
    float low = b.y;
    float high = b.z;
    if (now > SILENCE) {
        if (high < low) {
            low = now;
            high = now;
        }
        low = now < low ? now : low + (now - low) * (1.0 - exp(-dt / 45.0));
        high = now > high ? now : high + (now - high) * (1.0 - exp(-dt / 90.0));
    }
    float loud = high < low ? 0.5 : clamp((now - low) / max(high - low, 0.06), 0.0, 1.0);
    float swell = mix(a.x, loud, 1.0 - exp(-dt / 0.6));

    bool struck = drum > 0.5 && b.w <= 0.5;
    float since = struck ? 0.0 : min(a.y + dt, 10.0);
    float gap = struck ? a.y : a.w;
    float kick = max(drum, a.z * exp(-dt / 0.28));
    if (struck) kick = max(kick, 0.6 + 0.4 * drum);

    return texel == 0 ? vec4(AWAY + swell, AWAY + since, kick, gap)
                      : vec4(AWAY + now, AWAY + low, AWAY + high, drum);
}

// The wave a kick sends out, this long after it, at this distance from
// where it started: a soft band moving outwards that swells in rather than
// appearing, and fades as it goes.
float kickWave(float d, float since) {
    float radius = since * 1.1;
    float band = exp(-pow((d - radius) / (0.07 + 0.12 * since), 2.0));
    return band * smoothstep(0.0, 0.08, since) * exp(-since * 1.6);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec4 was = texelFetch(iChannel1, ivec2(fragCoord), 0);
    vec2 seed = floor(fragCoord);

    float dt = clamp(iTimeDelta, 0.0, 0.05);
    if (fragCoord.y < 1.0 && fragCoord.x < 2.0) {
        fragColor = keepState(int(fragCoord.x), dt);
        return;
    }
    vec4 state = texelFetch(iChannel1, ivec2(0, 0), 0) - vec4(AWAY, AWAY, 0.0, 0.0);
    float swell = iFrame < 2 ? 0.5 : clamp(state.x, 0.0, 1.0);
    float since = iFrame < 2 ? 10.0 : state.y;
    float before = since + (iFrame < 2 ? 10.0 : state.w);

    vec2 screen = iChannelResolution[2].xy;
    float aspect = screen.y > 0.0 ? screen.x / screen.y : 16.0 / 9.0;

    // The first frame: everywhere, still.
    if (was == vec4(0.0)) {
        fragColor = vec4(hash22(seed * 1.31 + 0.7), 0.0, 0.0);
        return;
    }

    float t = iTime;

    // What the music is doing: the bottom of the spectrum, the drums.
    float bass = 0.0;
    for (int i = 0; i < 8; i++) {
        bass += texture(iChannel0, vec2((float(i) + 0.5) / 512.0 * 3.0, 0.25)).x;
    }
    bass /= 8.0;
    float kick = iFrame < 2 ? 0.0 : state.z;
    float snare = lw_drums.y;
    float hat = lw_drums.z;

    // Where it is, with the screen's height one and its middle nought.
    vec2 uv = was.xy;
    vec2 p = (uv - 0.5) * vec2(aspect, 1.0);
    vec2 velocity = was.zw;

    // Carried by the current, as fast as the song is loud against itself:
    // nearly still in a quiet passage, rushing in a chorus.
    vec2 flow = current(p, t) * (0.012 + 0.11 * swell + 0.04 * bass);

    // Stirred: swirled round each stirrer with the bass, thrown out from
    // it on a kick, more the nearer it is.
    vec2 push = vec2(0.0);
    for (int i = 0; i < 3; i++) {
        vec2 d = p - stirrer(i, t, aspect);
        float r2 = dot(d, d);
        float near = exp(-r2 * 9.0);
        vec2 around = vec2(-d.y, d.x) / sqrt(r2 + 0.002);
        vec2 out_ = d / sqrt(r2 + 0.002);
        push += around * near * (0.7 * bass + 0.3 * snare) * (i == 1 ? -1.0 : 1.0);
        push += out_ * near * kick * 0.5;
    }

    // And the kick's wave, across the whole screen: out from the first
    // stirrer, so it starts somewhere new each time, the wave before it
    // let run on rather than cut off.
    vec2 fromWave = p - stirrer(0, t, aspect);
    float waveAt = length(fromWave);
    float wave = kickWave(waveAt, since) + kickWave(waveAt, before);
    push += fromWave / max(waveAt, 1e-3) * wave * (0.7 + 0.8 * swell) * 1.6;

    // The particle keeps most of what it had: the energy put in leaves
    // slowly, which is the trail. It settles back towards the current.
    velocity += push * dt * 4.0;
    // Let go of in about half a second, so one beat is over before the
    // next comes.
    velocity += (flow - velocity) * (1.0 - exp(-dt * 2.0));

    // A shiver on the hi-hats.
    vec2 jitter = (hash22(seed + vec2(float(iFrame) * 1.7, 3.3)) - 0.5) * hat * 0.009;

    p += velocity * dt + jitter;
    uv = p / vec2(aspect, 1.0) + 0.5;

    // Off one side and in at the other.
    uv = fract(uv);

    // A few start again somewhere at random every frame -- each lives for
    // some seconds -- so what the stirring piles up does not stay piled up
    // and what it empties fills again.
    if (hash12(seed + vec2(float(iFrame) * 0.37, 9.1)) < 0.0025) {
        uv = hash22(seed + vec2(float(iFrame) * 0.11, 1.7));
        velocity = vec2(0.0);
    }

    fragColor = vec4(uv, velocity);
}
