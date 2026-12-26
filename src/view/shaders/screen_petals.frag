#version 440

// Flowers lying over each other, for the mirrors of the kaleidoscope to look at: each
// petal with its veins, its light and its shadow on the one below, and threads with
// pollen at their ends.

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

const float kTurn = 6.2831853;

void flower(inout vec3 all, vec2 g, float size, float seed, bool below) {
    float r = length(g) / size;
    if (r > 1.25) { return; }
    float aa = grain / size;
    float n = 5.0 + floor(drawn(seed) * 3.0), sector = kTurn / n;
    float spin = drawn(seed + 3.0) * kTurn + time * 0.012 * (drawn(seed + 5.0) - 0.5);
    float angle = atan(g.y, g.x) + spin, k = floor(angle / sector + 0.5);
    float wide = 0.36 + 1.05 / n, veins = 13.0 + floor(drawn(seed + 1.0) * 6.0);
    // Three petals can lie over one place, the last of them on top.
    for (int j = -1; j <= 1; ++j) {
        float id = k + float(j), who = mod(id, n) + seed * 7.0;
        float a = angle - id * sector + 0.07 * (drawn(who) - 0.5);
        float x = r * cos(a) / (0.9 + 0.2 * drawn(who + 2.0)), y = r * sin(a);
        if (x < -0.05 || x > 1.25) { continue; }
        float wave = 0.035 * sin(x * 17.0 + who * 9.0) + 0.02 * sin(x * 41.0 + who * 5.0);
        float w = wide * pow(max(sin(3.14159 * pow(clamp(x, 0.0, 1.0), 0.58)), 0.0), 0.72) * (1.0 + wave);
        // Its shadow on what is under it, and then the petal itself.
        all *= mix(0.50, 1.0, smoothstep(-0.05, 0.16, max(abs(y + 0.05) - w, x - 1.05)));
        float cover = smoothstep(aa, -aa, max(abs(y) - w, x - 1.0));
        if (cover <= 0.0) { continue; }

        // Veins run out from the throat and part once on their way.
        float v = y / max(w, 0.02), rough = cloud(vec2(v * 5.0, who + x * 2.0)) - 0.5;
        float bend = v * veins + 0.7 * rough;
        float line = smoothstep(0.0, 0.42, abs(sin(bend)))
                   * mix(1.0, smoothstep(0.0, 0.5, abs(sin(bend * 2.0 + 1.57))), 0.55 * smoothstep(0.35, 0.8, x));
        float ridge = cos(bend) * sign(sin(bend)) * 0.24;
        float to = id * sector - spin;
        vec2 along = vec2(cos(to), sin(to)), beside = vec2(-along.y, along.x);
        vec3 up = normalize(vec3(along * 0.55 * (x - 0.45) + beside * (v * 0.75 + ridge), 1.0));
        float lit = max(dot(up, kLight), 0.0);

        vec3 c;
        if (below) {
            c = mix(five * 0.55, five * 1.7 + 0.08, smoothstep(0.1, 0.95, x));
        } else {
            c = mix(ground, one, smoothstep(0.02, 0.36, x));
            c = mix(c, two, smoothstep(0.34, 0.92, x + 0.10 * rough));
            c = mix(c, three, smoothstep(0.80, 0.99, max(abs(v), x * 0.99)) * 0.65);
        }
        c *= mix(0.62, 1.0, line);
        // The cells of it, which is what makes a petal shine from close by.
        float cell = cloud(g / size * 190.0 + seed), glance = max(dot(reflect(-kLight, up), vec3(0.0, 0.0, 1.0)), 0.0);
        glance *= glance;
        glance *= glance;
        c = c * (0.30 + 0.95 * lit) + three * glance * glance * glance * (0.10 + 0.55 * cell * cell);
        // Light through the thin rim.
        c += two * 0.22 * smoothstep(0.6, 1.0, abs(v)) * (1.0 - lit);
        c *= mix(0.45, 1.0, smoothstep(0.0, 0.30, r)) * (below ? 0.62 : 1.0);
        all = mix(all, c, cover);
    }
    if (below) { return; }

    // Threads out of the throat in two rings, each with a grain of pollen at its end.
    for (int ring = 0; ring < 2 && r < 0.58; ++ring) {
        float m = ring == 0 ? 17.0 : 11.0, far = ring == 0 ? 0.42 : 0.25, step_ = kTurn / m;
        float about = angle + float(ring) * 0.31, at = floor(about / step_ + 0.5);
        for (int j = -1; j <= 1; ++j) {
            float id = mod(at + float(j), m) + seed * 3.0 + float(ring) * 40.0, end = far * (0.78 + 0.44 * drawn(id));
            float a = about - (at + float(j)) * step_ + 0.20 * (drawn(id + 1.0) - 0.5) + 0.16 * sin(r * 9.0 + drawn(id + 2.0) * 6.0);
            vec2 q = r * vec2(cos(a), sin(a)), b = (q - vec2(end, 0.0)) / vec2(0.036, 0.024);
            float thread = max(abs(q.y) - 0.0075, max(q.x - end, 0.03 - q.x)), bead = length(b) - 1.0;
            all *= mix(0.45, 1.0, smoothstep(-0.012, 0.03, min(thread, bead * 0.026) + 0.004));
            all = mix(all, mix(one, three, smoothstep(0.04, end, q.x)) * (0.65 + 0.5 * smoothstep(0.008, -0.008, q.y)),
                      smoothstep(aa, -aa, thread));
            float seen = smoothstep(aa / 0.026, -aa / 0.026, bead);
            if (seen > 0.0) {
                vec2 lean = turned((at + float(j)) * step_ - spin - float(ring) * 0.31) * b;
                float lit = max(dot(normalize(vec3(lean, sqrt(max(1.0 - dot(b, b), 0.0)) + 0.15)), kLight), 0.0);
                all = mix(all, four * (0.75 + 0.5 * cloud(b * 7.0 + id)) * (0.35 + 0.95 * lit) + 0.5 * pow(lit, 18.0), seen);
            }
        }
    }
    float hub = r / 0.075, seen = smoothstep(1.0 + aa / 0.075, 1.0 - aa / 0.075, hub);
    if (seen > 0.0) {
        vec3 up = normalize(vec3(g / size / 0.075, sqrt(max(1.0 - hub * hub, 0.0)) + 0.2));
        all = mix(all, five * (0.35 + 0.9 * max(dot(up, kLight), 0.0)) * (0.8 + 0.4 * cloud(g / size * 120.0)), seen);
    }
}

vec3 pattern(vec2 q) {
    vec3 all = mix(ground, five, 0.4) * (0.2 + 0.4 * cloud(q * 3.0));
    for (int layer = 0; layer < 2; ++layer) {
        bool below = layer == 0;
        vec2 p = below ? q / 0.78 + vec2(4.3, 1.7) + time * vec2(0.006, -0.004) : q, cell = floor(p);
        for (int i = 0; i < 9; ++i) {
            vec2 c = cell + vec2(mod(float(i), 3.0) - 1.0, floor(float(i) / 3.0) - 1.0);
            vec2 at = c + 0.5 + 0.42 * (pair(c + float(layer) * 31.0) - 0.5);
            float size = below ? 0.86 : 0.56 + 0.26 * drawn(c + 5.0);
            flower(all, p - at, size, drawn(c + 9.0 + float(layer) * 13.0) * 50.0, below);
        }
    }
    return all;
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
    if (inside(p)) { colour = pattern(p * 1.95 + time * vec2(0.0273, 0.0169) + vec2(3.2, 8.4)); }
    fragColor = vec4(sqrt(max(colour, 0.0) * 0.5), 1.0);
}
