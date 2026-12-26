#version 440

// Pieces of coloured glass in a dark box, for the mirrors of the kaleidoscope to look
// at: rounds, rods and cut ones, that let through what lies behind them.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float time;
    // How far the tube has been turned.
    float turn;
    // One pixel of the picture, in the pattern's own measure.
    float grain;
    // The ground and five more, as light is added up rather than as it is written down.
    vec3 ground;
    vec3 one;
    vec3 two;
    vec3 three;
    vec3 four;
    vec3 five;
};

const float kHigh = 0.8660254;
const vec3 kLight = vec3(-0.4658, 0.5776, 0.6707);

float drawn(float n) { return fract(sin(n * 91.3458) * 47453.5453); }
float drawn(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}
vec2 pair(vec2 p) { return vec2(drawn(p), drawn(p + 17.17)); }
float cloud(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(drawn(i), drawn(i + vec2(1.0, 0.0)), f.x),
               mix(drawn(i + vec2(0.0, 1.0)), drawn(i + vec2(1.0, 1.0)), f.x), f.y);
}
mat2 turned(float a) { float c = cos(a), s = sin(a); return mat2(c, s, -s, c); }

// How far outside a piece with n sides it is, and which way out.
vec3 cut(vec2 p, float n, float r) {
    float s = 6.2831853 / n, a = floor(atan(p.y, p.x) / s + 0.5) * s;
    vec2 d = vec2(cos(a), sin(a));
    return vec3(dot(p, d) - r, d);
}

vec3 pick(float n) {
    n *= 4.99;
    return n < 1.0 ? one : n < 2.0 ? two : n < 3.0 ? three : n < 4.0 ? four : five;
}

vec3 pattern(vec2 q) {
    float glow = 0.80 + 0.45 * cloud(q * 1.6 + time * 0.02);
    vec3 light = mix(ground, mix(five, two, cloud(q * 0.8 + 4.0)), 0.16) * glow * 0.55, shine = vec3(0.0);
    for (int layer = 0; layer < 4; ++layer) {
        float l = float(layer), zoom = 0.92 + 0.20 * l, aa = grain * zoom;
        vec2 p = turned(l * 1.3 + time * 0.017 * (mod(l, 2.0) * 2.0 - 1.0) * (1.0 + 0.3 * l)) * q * zoom + l * 7.7;
        vec2 cell = floor(p);
        for (int i = 0; i < 9; ++i) {
            vec2 c = cell + vec2(mod(float(i), 3.0) - 1.0, floor(float(i) / 3.0) - 1.0);
            float id = drawn(c + l * 19.0), kind = drawn(id * 77.0), size = 0.27 + 0.30 * drawn(id * 31.0);
            vec2 g = p - (c + 0.5 + 0.55 * (pair(c + l * 5.0) - 0.5));
            float reach = dot(g, g);
            if (id < 0.16 || reach > 1.1) { continue; }
            mat2 way = turned(id * 40.0 + time * 0.05 * (id - 0.6));
            g = way * g;
            vec3 out_;
            if (kind < 0.24) {
                float r = sqrt(reach);
                out_ = vec3(r - size * 0.62, g / max(r, 0.0001));
            } else if (kind < 0.42) {
                // Said without a choice between two: one graphics driver gives up on it.
                vec2 w = abs(g) - vec2(size * 1.5, size * 0.17);
                float ends = step(w.y, w.x);
                out_ = vec3(max(w.x, w.y), sign(g.x) * ends, sign(g.y) * (1.0 - ends));
            } else {
                g.x *= 0.72 + 0.6 * drawn(id * 13.0);
                out_ = cut(g, 3.0 + floor(drawn(id * 9.0) * 3.0), size * 0.66);
            }
            float cover = smoothstep(aa, -aa, out_.x);
            vec3 tint = pick(drawn(id * 23.0));
            // A line of light beside it, where it bends what falls through.
            shine += 0.07 * exp(-max(out_.x, 0.0) * 34.0) * (1.0 - cover) * tint;
            if (cover <= 0.0) { continue; }

            vec3 deep = pow(max(tint, 0.02), vec3(0.62 + 0.7 * drawn(id * 5.0)));
            float bevel = smoothstep(-0.085, -0.01, out_.x), face = max(dot(out_.yz * way, kLight.xy), 0.0);
            // Streaks in it, and a bubble here and there.
            vec3 through = deep * (0.88 + 0.30 * cloud(g * 9.0 + id * 30.0))
                         * (1.0 + 0.5 * smoothstep(0.90, 0.97, cloud(g * 26.0 + id * 50.0)));
            if (kind < 0.24) { through *= 0.70 + smoothstep(size * 0.62, 0.0, length(g + 0.09 * size)); }
            through *= mix(1.0, 0.40 + 0.40 * face, bevel * 0.85);
            light = mix(light, through * (0.42 + 0.30 * glow) + light * (0.35 + 0.9 * deep), cover * 0.90);
            shine += cover * mix(vec3(1.0), tint, 0.35)
                   * (bevel * face * face * 0.5 + 0.8 * smoothstep(0.012, 0.0, abs(out_.x + 0.02)) * face);
        }
    }
    return light * 1.25 + shine;
}

// Only the triangle between the mirrors is seen, and a little round it where the
// picture is softened: the rest of the sheet is left out, which is half of the work.
bool inside(out vec2 p) {
    p = qt_TexCoord0 * (vec2(1.0, kHigh) + 0.12) - 0.06;
    float a = -p.y, b = -dot(p, vec2(kHigh, -0.5)), c = -dot(p - vec2(1.0, 0.0), vec2(-kHigh, -0.5));
    if (max(a, max(b, c)) > 0.07) { return false; }
    // Turned over at the edge, as the mirror would.
    if (a > 0.0) { p.y = -p.y; }
    if (b > 0.0) { p += 2.0 * b * vec2(kHigh, -0.5); }
    if (c > 0.0) { p += 2.0 * c * vec2(-kHigh, -0.5); }
    p = turned(turn) * (p - vec2(0.5, 0.2886751));
    return true;
}

void main() {
    vec2 p;
    vec3 colour = ground;
    if (inside(p)) { colour = pattern(p * 2.3 + time * vec2(0.021, 0.013) + vec2(1.0, 4.0)); }
    fragColor = vec4(sqrt(max(colour, 0.0) * 0.5), 1.0);
}
