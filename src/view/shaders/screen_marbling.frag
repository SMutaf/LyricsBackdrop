#version 440

// Paint let fall on water and combed, for the mirrors of the kaleidoscope to look at.
// Each drop pushes what was there aside without mixing with it, so a place is asked,
// from the last drop to the first, whose it is; and before that the combs are drawn
// back out of it.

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

vec3 pattern(vec2 q) {
    vec2 at = q;
    float t = time * 0.05;
    // The last stroke, a slow whirl of the water in three places.
    for (int i = 0; i < 3; ++i) {
        float n = float(i);
        vec2 c = 1.15 * vec2(sin(n * 2.4 + 0.6), cos(n * 2.4 + 0.6)), d = q - c;
        q = c + turned((n - 0.45) * 1.5 * exp(-length(d) * 2.1) * (1.0 + 0.25 * sin(t + n))) * d;
    }
    // Two combs across each other, and a fine one after them.
    q.x += 0.17 * sin(q.y * 6.4 + 0.7 * sin(t * 1.3));
    q.y += 0.13 * sin(q.x * 9.0 + 1.0 + 0.5 * sin(t));
    q.x += 0.045 * sin(q.y * 23.0);

    float whose = -1.0, near = 1.0;
    for (int i = 0; i < 72; ++i) {
        // Four paints one inside another before the hand moves on.
        float id = float(i), spot = floor(id / 4.0), nth = id - spot * 4.0;
        vec2 c = 3.3 * (pair(vec2(spot * 3.7, spot + 11.0)) - 0.5), d = q - c;
        float r = (0.075 + 0.075 * nth) * (0.75 + 0.7 * drawn(spot + 60.0)), l = dot(d, d);
        if (l < r * r) {
            whose = fract(drawn(spot + 5.0) + nth * 0.381966);
            near = 1.0 - l / (r * r);
            break;
        }
        q = c + d * sqrt(1.0 - r * r / l);
    }
    vec3 c = ground;
    if (whose >= 0.0) {
        float n = whose * 6.0;
        c = n < 1.1 ? one : n < 2.2 ? two : n < 3.3 ? three : n < 4.2 ? four : n < 5.1 ? five : ground;
        // Paint lies a little thicker at the rim of its drop.
        c *= mix(0.78, 1.04, smoothstep(0.0, 0.16, near));
    }

    // Small stones, open rings in the paint.
    vec2 g = at * 9.0 + 0.5 * vec2(cloud(at * 3.0), cloud(at * 3.0 + 9.0)), cell = floor(g);
    float has = step(0.80, drawn(cell + 3.0)), size = 0.05 + 0.15 * drawn(cell + 8.0), aa = grain * 9.0;
    float stone = length(g - cell - 0.5 - 0.5 * (pair(cell) - 0.5)) - size;
    c = mix(c, three * 0.96, has * smoothstep(aa, -aa, stone));
    c = mix(c, ground, has * smoothstep(aa, -aa, stone + 0.55 * size));
    // The paper it was lifted onto.
    return c * (0.94 + 0.10 * cloud(at * 170.0) + 0.06 * (cloud(at * 37.0) - 0.5)) * 0.88;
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
    if (inside(p)) { colour = pattern(p * 1.9 + 0.55 * vec2(sin(time * 0.031), cos(time * 0.043))); }
    fragColor = vec4(sqrt(max(colour, 0.0) * 0.5), 1.0);
}
