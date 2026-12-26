#version 440

// The cover through a cut stone, for the mirrors of the kaleidoscope to look at. Every
// facet shows another part of it, so the lines between them are sharp however small
// the cover came.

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

layout(binding = 1) uniform sampler2D cover;

const float kHigh = 0.8660254;
const vec3 kLight = vec3(-0.4658, 0.5776, 0.6707);

float drawn(float n) { return fract(sin(n * 91.3458) * 47453.5453); }
float drawn(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}
vec2 pair(vec2 p) { return vec2(drawn(p), drawn(p + 17.17)); }
mat2 turned(float a) { float c = cos(a), s = sin(a); return mat2(c, s, -s, c); }

// The part of the cover that a facet leaning that way shows, with the light on it.
vec3 face(vec2 q, vec2 lean) {
    vec2 at = 0.5 + 0.10 * vec2(sin(time * 0.05), cos(time * 0.037)) + q * 0.62 + lean * 0.75, apart = lean * 0.008;
    // Past the edge of the cover it is there again, turned over.
    vec3 c = vec3(texture(cover, abs(mod(at - apart + 1.0, 2.0) - 1.0)).r, texture(cover, abs(mod(at + 1.0, 2.0) - 1.0)).g,
                  texture(cover, abs(mod(at + apart + 1.0, 2.0) - 1.0)).b);
    c = pow(c, vec3(2.2));
    c = max(mix(vec3(dot(c, vec3(0.3, 0.6, 0.1))), c, 1.18), 0.0);
    vec3 up = normalize(vec3(lean, 1.0));
    return c * (0.50 + 0.95 * max(dot(up, kLight), 0.0))
         + 0.45 * pow(max(dot(reflect(-kLight, up), vec3(0.0, 0.0, 1.0)), 0.0), 26.0);
}

vec3 pattern(vec2 q) {
    vec2 g = q * 3.1 + time * vec2(0.021, -0.016), cell = floor(g), who = cell, to = vec2(0.0), way = vec2(0.0);
    float best = 9.0, edge = 9.0;
    for (int i = 0; i < 9; ++i) {
        vec2 c = cell + vec2(mod(float(i), 3.0) - 1.0, floor(float(i) / 3.0) - 1.0);
        vec2 d = c + 0.15 + 0.70 * pair(c + 2.0) - g;
        float l = dot(d, d);
        if (l < best) { best = l; who = c; to = d; }
    }
    // How far it is to the next one, and which way.
    for (int i = 0; i < 25; ++i) {
        vec2 c = who + vec2(mod(float(i), 5.0) - 2.0, floor(float(i) / 5.0) - 2.0);
        vec2 d = c + 0.15 + 0.70 * pair(c + 2.0) - g, apart = d - to;
        float far = dot(apart, apart);
        if (far > 0.0001) {
            vec2 n = apart * inversesqrt(far);
            float l = dot(0.5 * (to + d), n);
            if (l < edge) { edge = l; way = n; }
        }
    }

    // Flat on top, and a cut face going down to each of the others. Each is asked for its
    // own part of the cover and the two are laid beside each other: a lean on its way from
    // one to the other would run through half of the cover in a line as thin as a hair.
    vec2 lean = 0.55 * (pair(who + 4.0) - 0.5);
    vec3 c = mix(face(q, lean), face(q, lean + 0.55 * way), smoothstep(0.185 + 1.5 * grain, 0.185 - 1.5 * grain, edge));
    vec3 up = normalize(vec3(lean + 0.55 * way * step(edge, 0.185), 1.0));
    float lit = max(dot(up, kLight), 0.0);

    float aa = grain * 3.1;
    float ridge = smoothstep(0.012 + aa, 0.0, abs(edge - 0.185)) * 0.55 + smoothstep(0.010 + aa, 0.0, edge) * 0.8;
    c = mix(c, mix(three, vec3(1.0), 0.5) * (0.35 + 0.9 * lit), ridge * (0.25 + 0.75 * lit * lit * lit));
    // A white cover would fill the display with light.
    return c * 1.12 / (1.0 + 0.45 * c);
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
    if (inside(p)) { colour = pattern(p); }
    fragColor = vec4(sqrt(max(colour, 0.0) * 0.5), 1.0);
}
