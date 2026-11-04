#version 440

// One particle of the ring, as a small quad built here.
//
// Nothing is kept between frames. Each particle has a place it belongs — a
// point on the ring, worked out once when the geometry was built — and every
// frame it is displaced from there by noise sampled at where it sits and how
// far the wandering has travelled. That is why forty thousand of them cost
// what four thousand do on the processor: the processor does not move them.
//
// The simplex noise below is adapted from webgl-noise by Ian McEwan (Ashima
// Arts) and Stefan Gustavson, used under the MIT License. The licence and
// the copyright lines are in THIRD_PARTY_NOTICES.md at the root of this
// repository.

layout(location = 0) in vec2 position;

// What makes this particle its own: where it sits round the ring, how far
// across the band it is, a phase of its own so that two particles in the
// same place do not move as one, and how big it is drawn.
layout(location = 1) in vec4 seed;

// Which corner of the particle's quad this is, from -1 to 1 both ways.
layout(location = 2) in vec2 corner;

layout(location = 0) out vec4 v_colour;
layout(location = 1) out vec2 v_corner;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // The ring, in the item's own pixels.
    float radius;
    float band;

    // What the music is doing to it: how far out it is pushed, how far the
    // smoke has spread, and how far the wandering has travelled.
    float swell;
    float spread;
    float drift;

    // How far the smoke wanders at all, and how big one particle is.
    float wander;
    float grain;

    vec2 centre;

    // Whether the colour runs round the ring, and how bright one particle
    // is before anything is added to anything.
    float gradient;
    float brightness;

    vec4 colour;
    vec4 colourTo;
};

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

    vec4 norm =
        roughInverseSqrt(vec4(dot(p0, p0), dot(p1, p1), dot(p2, p2), dot(p3, p3)));
    p0 *= norm.x;
    p1 *= norm.y;
    p2 *= norm.z;
    p3 *= norm.w;

    vec4 m = max(0.6 - vec4(dot(x0, x0), dot(x1, x1), dot(x2, x2), dot(x3, x3)), 0.0);
    m = m * m;

    return 42.0 * dot(m * m, vec4(dot(p0, x0), dot(p1, x1), dot(p2, x2), dot(p3, x3)));
}

void main() {
    float turn = seed.x * 6.2831853;
    vec2 out1 = vec2(cos(turn), sin(turn));
    vec2 along = vec2(-out1.y, out1.x);

    // Where it belongs, with the ring pushed out by whatever the music is
    // doing to it. The place itself came with the particle.
    vec2 rest = position + out1 * radius * swell;

    // And where the smoke has carried it. Two samples of the same field a
    // long way apart, so that the two directions are not the same wander.
    vec3 at = vec3(out1 * 1.7, drift + seed.z);

    float outward = noiseAt(at);
    float sideways = noiseAt(at + vec3(19.3, 7.1, 3.7));

    float reach = band * wander * (0.45 + 1.35 * spread);
    vec2 wandered = rest + (out1 * outward + along * sideways) * reach;

    // Thinner at the edges of the band than in the middle of it, which is
    // what makes a band of smoke rather than a band of dots.
    float acrossBand = clamp(abs(seed.y), 0.0, 1.0);
    float weight = (1.0 - acrossBand * acrossBand) * brightness;

    vec4 tint = (gradient > 0.5) ? mix(colour, colourTo, seed.x) : colour;

    v_colour = vec4(tint.rgb, tint.a * weight);
    v_corner = corner;

    // The particle's own quad, built here so that nothing but a corner has
    // to be stored for it.
    float size = grain * (0.55 + 0.9 * seed.w);

    gl_Position = qt_Matrix * vec4(wandered + corner * size, 0.0, 1.0);
}
