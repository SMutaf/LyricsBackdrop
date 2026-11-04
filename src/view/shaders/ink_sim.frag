#version 440

// One step of the ink.
//
// Every filament is one texel of a float texture holding where it is and
// how fast it is going. This pass reads the texture it was in last frame
// and writes where everything has got to, into the other one; next frame
// the two swap over. Nothing here starts from a resting place — a filament
// carries on from wherever it was, which is the whole reason the ink flows
// rather than pulsing.
//
// What moves them is curl noise: the curl of a noise field, which has no
// sources or sinks, so ink carried by it never piles up or thins out into
// nothing. The technique is the one from the curl-noise particle work
// credited in THIRD_PARTY_NOTICES.md, and the noise itself is the simplex
// noise credited there too.

layout(location = 0) in vec2 v_at;
layout(location = 0) out vec4 fragColor;

layout(binding = 1) uniform sampler2D wasAt;

layout(std140, binding = 0) uniform buf {
    // How long a step is, and how far the flow has carried altogether. Not
    // called step: that is the name of a function this shader needs.
    float dt;
    float travelled;

    // What the music is doing.
    float burst;
    float flow;
    float turbulence;
    float detail;

    // Where filaments are born, and how wide that birthplace is.
    vec2 core;
    float spark;

    // How long one lives, in seconds, and how many texels a row of the
    // state holds, so that a texel can work out which filament it is.
    float life;
    float across;

    // The paper's shape, so that a round splash is round on a wide screen.
    float aspect;
};

// --- noise ---------------------------------------------------------------

vec3 wrapped(vec3 x) {
    return x - floor(x * (1.0 / 289.0)) * 289.0;
}

vec4 wrapped(vec4 x) {
    return x - floor(x * (1.0 / 289.0)) * 289.0;
}

vec4 shuffled(vec4 x) {
    return wrapped(((x * 34.0) + 1.0) * x);
}

vec4 roughInverseSqrt(vec4 r) {
    return 1.79284291400159 - 0.85373472095314 * r;
}

float noiseAt(vec3 v) {
    const vec2 C = vec2(1.0 / 6.0, 1.0 / 3.0);
    const vec4 D = vec4(0.0, 0.5, 1.0, 2.0);

    vec3 i = floor(v + dot(v, C.yyy));
    vec3 x0 = v - i + dot(i, C.xxx);

    vec3 g = step(x0.yzx, x0.xyz);
    vec3 l = 1.0 - g;
    vec3 i1 = min(g.xyz, l.zxy);
    vec3 i2 = max(g.xyz, l.zxy);

    vec3 x1 = x0 - i1 + C.xxx;
    vec3 x2 = x0 - i2 + C.yyy;
    vec3 x3 = x0 - D.yyy;

    i = wrapped(i);
    vec4 p = shuffled(shuffled(shuffled(i.z + vec4(0.0, i1.z, i2.z, 1.0)) + i.y +
                               vec4(0.0, i1.y, i2.y, 1.0)) +
                      i.x + vec4(0.0, i1.x, i2.x, 1.0));

    float seventh = 0.142857142857;
    vec3 ns = seventh * D.wyz - D.xzx;

    vec4 j = p - 49.0 * floor(p * ns.z * ns.z);

    vec4 xp = floor(j * ns.z);
    vec4 yp = floor(j - 7.0 * xp);

    vec4 x = xp * ns.x + ns.yyyy;
    vec4 y = yp * ns.x + ns.yyyy;
    vec4 h = 1.0 - abs(x) - abs(y);

    vec4 b0 = vec4(x.xy, y.xy);
    vec4 b1 = vec4(x.zw, y.zw);

    vec4 s0 = floor(b0) * 2.0 + 1.0;
    vec4 s1 = floor(b1) * 2.0 + 1.0;
    vec4 sh = -step(h, vec4(0.0));

    vec4 a0 = b0.xzyw + s0.xzyw * sh.xxyy;
    vec4 a1 = b1.xzyw + s1.xzyw * sh.zzww;

    vec3 p0 = vec3(a0.xy, h.x);
    vec3 p1 = vec3(a0.zw, h.y);
    vec3 p2 = vec3(a1.xy, h.z);
    vec3 p3 = vec3(a1.zw, h.w);

    vec4 norm = roughInverseSqrt(vec4(dot(p0, p0), dot(p1, p1), dot(p2, p2), dot(p3, p3)));
    p0 *= norm.x;
    p1 *= norm.y;
    p2 *= norm.z;
    p3 *= norm.w;

    vec4 m = max(0.6 - vec4(dot(x0, x0), dot(x1, x1), dot(x2, x2), dot(x3, x3)), 0.0);
    m = m * m;

    return 42.0 * dot(m * m, vec4(dot(p0, x0), dot(p1, x1), dot(p2, x2), dot(p3, x3)));
}

// The curl of the noise field. A field made this way has nothing flowing
// into it and nothing flowing out, which is what keeps ink carried by it in
// strands rather than in clumps and holes.
vec2 curlAt(vec2 at, float when, float fineness) {
    const float apart = 0.004;

    float up = noiseAt(vec3(at.x, at.y + apart, when) * fineness);
    float down = noiseAt(vec3(at.x, at.y - apart, when) * fineness);
    float right = noiseAt(vec3(at.x + apart, at.y, when) * fineness);
    float left = noiseAt(vec3(at.x - apart, at.y, when) * fineness);

    return vec2(up - down, left - right) / (2.0 * apart);
}

// --- odds and ends -------------------------------------------------------

float hashed(float n) {
    return fract(sin(n * 12.9898) * 43758.5453);
}

void main() {
    vec4 was = texture(wasAt, v_at);

    vec2 pos = was.xy;
    vec2 vel = was.zw;

    // Which filament this texel holds, and the two numbers that are its
    // own for as long as it exists.
    float index = floor(v_at.y * across) * across + floor(v_at.x * across);
    float offset = hashed(index + 1.0);
    float spin = hashed(index + 71.3);

    // Born, and born again every time its life runs out. Which life it is
    // in comes from the clock rather than from anything stored, so there is
    // no age to keep and no list of dead ones to walk.
    float ownLife = life * (0.55 + 0.9 * hashed(index + 13.7));
    float now = (travelled + offset * ownLife) / ownLife;
    float before = (travelled - flow * dt + offset * ownLife) / ownLife;

    bool born = floor(now) != floor(before) || was == vec4(0.0);

    if (born) {
        // Near the core, in a small splash rather than at a point.
        float turn = spin * 6.2831853;
        float away = spark * (0.25 + 0.75 * hashed(index + 5.1));

        pos = core + vec2(cos(turn) * away / aspect, sin(turn) * away);

        // Thrown outward at whatever the last beat was worth. A quiet
        // passage still gives them somewhere to go, slowly.
        float thrown = 0.06 + 1.5 * burst;
        vel = vec2(cos(turn) / aspect, sin(turn)) * thrown;
    } else {
        // Carried by the flow. The fine octave is what the top of the
        // sound adds: the same field again, smaller and weaker.
        vec2 carried = curlAt(pos, travelled * 0.35, 2.6);
        vec2 fine = curlAt(pos + vec2(17.0, 9.0), travelled * 0.9, 9.0) * detail * 0.35;

        vec2 force = (carried + fine) * (0.25 + 1.5 * turbulence);

        vel += force * dt;

        // Slowed as it goes, so a thrown filament stops being a throw and
        // becomes part of the flow.
        vel *= exp(-1.9 * dt);

        pos += vel * dt * flow;
    }

    // Off the paper is as good as dead: it comes back at the core next
    // time its life runs out, and in the meantime it is not drawn.
    fragColor = vec4(pos, vel);
}
