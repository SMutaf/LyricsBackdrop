#version 440

// A jet of thick smoke out of the lower left corner, all of it worked out from how far its
// front has got and how much has gone by since, so that it can be let run, held back and
// wound in again.
//
// What comes out is not a colour yet: how much light there is on it, how much of the
// ground it hides, and how much of that is in front of the words.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // How far its front is, for which moment its billows are drawn, and how much smoke
    // has gone by.
    float front;
    float home;
    float flow;
    // It breathes and sways a little.
    float puff;
    float sway;
    float zoom;
    // How wide the display is beside its height, and in how many dots this is drawn.
    float wide;
    vec2 pixels;
};

layout(binding = 1) uniform sampler2D large;
layout(binding = 2) uniform sampler2D small;

// How the jet slows as it goes, and when its billows are round: never later than it gets.
const float K = 1.80, ROUND = 3.36;
const float DEEP = 1.30, LEVEL = 0.60, PLANE = 0.34;
// The way it blows, two directions across it, and where its light comes from.
const vec3 AX = vec3(0.866471, 0.489532, 0.097906);
const vec3 E1 = vec3(0.491895, -0.870654, 0.0);
const vec3 E2 = vec3(-0.085243, -0.048160, 0.995196);
const vec3 LIGHT = vec3(-0.286039, 0.819978, 0.495801);

float far;
vec3 mouth;

// See screen_billow.frag.
vec2 look(sampler2D cube, vec3 p) {
    p = fract(p);
    float z = p.z * 128.0 - 0.5;
    z += z < 0.0 ? 128.0 : 0.0;
    float k = floor(z), row = floor(k / 12.0);
    vec2 slice = vec2(k - row * 12.0, row);
    vec4 t = textureLod(cube, (slice * 130.0 + 1.0 + p.xy * 128.0) / vec2(1560.0, 1430.0), 0.0);
    return mix(t.xz, t.yw, z - k);
}

// How far outside the jet a place is, if it were smooth, and how thick it is there.
float body(vec3 r, out float w) {
    float t = clamp(dot(r, AX), 0.0, far);
    w = 0.06 + 0.265 * t;
    return length(r - AX * t) - w;
}

vec3 bend(vec3 p) {
    vec3 r = p - mouth;
    r.y += 0.030 * r.x * r.x + sway * r.x * sin(r.x * 1.9 - flow * 9.0);
    return r;
}

// Where a bit of smoke would be at the one moment the billows are drawn for.
vec3 homeOf(vec3 r) {
    float s = length(r);
    vec3 d = r / s;
    return vec3(dot(d, E1), dot(d, E2), 0.5 * log(max(s * s + 2.0 * K * (ROUND - home), 0.02)));
}

float lumps(vec3 r, bool fine) {
    vec3 q = homeOf(r);
    // Near the mouth it is drawn out so long that the smallest would be scratches.
    float keep = smoothstep(0.42, 0.86, length(r) * exp(-q.z));
    q.z -= flow;
    vec2 m = look(large, q * 0.45 + vec3(0.13, 0.4, flow * 0.30));
    q += vec3(0.20, -0.16, 0.12) * (m.y - 0.5);
    vec2 a = look(large, q * 0.95);
    float middling = look(small, q * 0.95).x;
    // The small ones sit on the large ones, and hardly in the clefts between them.
    float n = a.x * 0.52 + (m.y - 0.5) * 0.55 + m.x * 0.22
              + mix(0.10, middling * 0.24 * (0.35 + 0.65 * a.x), 0.25 + 0.75 * keep);
    if (!fine) {
        return n + 0.06;
    }
    vec2 b = look(small, q * 2.15 + vec3(0.2 + flow * 0.22, 0.5, 0.1 - flow * 0.35) + 0.05 * (a.y - 0.5));
    return n + mix(0.06, (b.x * 0.125 + b.y * 0.078) * (0.4 + 0.6 * middling), keep);
}

float map(vec3 p, bool fine) {
    vec3 r = bend(p);
    float w, d = body(r, w);
    return d > w * 0.75 ? d - w * 0.42 : d + w * (DEEP * (LEVEL - lumps(r, fine)));
}

void main() {
    mouth = vec3(-wide - 0.62, -1.36, -0.15);
    far = max(0.0, sqrt(2.0 * K * max(front, 1e-4)) / 1.18 - 0.05) * (1.0 + puff);

    vec2 dot_ = floor(qt_TexCoord0 * pixels);
    vec2 q = vec2(qt_TexCoord0.x * 2.0 - 1.0, 1.0 - qt_TexCoord0.y * 2.0) * vec2(wide, 1.0) / zoom;
    vec3 eye = vec3(0.0, 0.0, 4.6), dir = normalize(vec3(q, 0.0) - eye);
    float grain = fract(52.9829189 * fract(dot(dot_, vec2(0.06711056, 0.00583715))));

    float t = 3.1 + 0.04 * grain, a = 0.0, light = 0.0, ahead = 0.0, lit = -1.0;
    for (int i = 0; i < 90; ++i) {
        vec3 p = eye + dir * t, r = bend(p);
        float w, smoothly = body(r, w), go;
        // Well outside it there is nothing to look up.
        if (smoothly > w * 0.75) {
            go = max(0.02, (smoothly - w * 0.42) * 0.85);
        } else {
            float d = smoothly + w * (DEEP * (LEVEL - lumps(r, true)));
            float thick = 0.035 * w + 0.003, here = smoothstep(thick, -thick * 2.2, d);
            go = max((0.005 + 0.011 * w) * (0.55 + 0.75 * grain), d * 0.50);
            if (here > 0.0) {
                float got = (1.0 - a) * (1.0 - exp(-here * go * 60.0 / (0.25 + w)));
                // How much of the way out towards the light is clear, a little way off and
                // further. What hardly shows is as light as what is in front of it.
                if (got > 0.05 || lit < 0.0) {
                    float near = map(p + LIGHT * w * 0.13, true) / w, off = map(p + LIGHT * w * 0.50, false) / w;
                    float open = map(p + vec3(0.10, -0.10, 1.0) * w * 0.22, true) / w;
                    float sun = smoothstep(-0.07, 0.17, near) * smoothstep(-0.30, 0.42, off);
                    lit = 0.06 + 0.62 * sun + 0.34 * smoothstep(-0.10, 0.24, open) * (0.35 + 0.65 * sun);
                }
                light += got * lit;
                a += got;
                ahead += p.z > PLANE ? got : 0.0;
                if (a > 0.97) { break; }
            } else if (d < w * 0.11) {
                // Threads that come off it at the edge.
                vec3 h = homeOf(r);
                h.z -= flow;
                vec2 c = look(large, h * 0.9 + vec3(0.4, 0.1, flow * 0.3));
                go = max(go, d * 0.55);
                // Here and there only.
                float some = smoothstep(0.42, 0.62, c.y) * smoothstep(0.11, 0.01, d / w);
                if (some > 0.02) {
                    float drift = look(large, h * vec3(1.9, 1.9, 1.5) + 0.42 * vec3(c.y, c.y * 0.5 + c.x * 0.5, c.x) + 0.3).y;
                    float thread = smoothstep(0.075, 0.0, abs(drift - 0.47)) * some;
                    float got = (1.0 - a) * (1.0 - exp(-thread * go * 9.0 / (0.25 + w)));
                    light += got * 0.40;
                    a += got;
                    ahead += p.z > PLANE ? got : 0.0;
                }
            }
        }
        t += go;
        if (t > 6.1) { break; }
    }
    fragColor = vec4(light, a, ahead, 1.0);
}
