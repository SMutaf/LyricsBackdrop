#version 440

// The turntable's arm: a pivot, a bent tube of polished metal, a weight at
// its back and a cartridge at its end, and the shadow all of it throws. Drawn
// where it rests and turned about its pivot by whoever shows it.
//
// In the turntable's units, from the plate's middle with y upwards; the
// piece of the plate this covers is said by `origin` and `span`.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // The top left corner and the size of the piece, in units.
    vec2 origin;
    vec2 span;
    // One pixel of the screen, in units.
    float px;
    // How bright the metal is, and the colour of the stylus' lug.
    float metal;
    vec4 lug;
};

float roundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

const vec2 kPivot = vec2(18.0, 176.0);
const vec2 kElbow = vec2(4.0, -40.0);
const vec2 kTip = vec2(-122.0, -116.0);

// The parts, as distances: tube, bent end, cartridge, weight, pivot.
void partsAt(vec2 z, out vec2 across1, out vec2 across2, out vec2 head, out vec2 weight, out float d[5]) {
    vec2 ab = kElbow - kPivot;
    vec2 az = z - kPivot;
    across1 = az - ab * clamp(dot(az, ab) / dot(ab, ab), -0.26, 1.0);
    d[0] = length(across1) - 4.6;

    vec2 cd = kTip - kElbow;
    vec2 cz = z - kElbow;
    across2 = cz - cd * clamp(dot(cz, cd) / dot(cd, cd), 0.0, 1.0);
    d[1] = length(across2) - 4.6;

    vec2 on = normalize(cd);
    vec2 hz = z - kTip;
    head = vec2(dot(hz, on), dot(hz, vec2(-on.y, on.x)));
    d[2] = roundedBox(head - vec2(10.0, 0.0), vec2(24.0, 10.0), 4.0);

    vec2 up = normalize(ab);
    vec2 wz = z - (kPivot - ab * 0.24);
    weight = vec2(dot(wz, up), dot(wz, vec2(-up.y, up.x)));
    d[3] = roundedBox(weight, vec2(17.0), 5.0);
    d[4] = length(z - kPivot) - 31.0;
}

void main() {
    vec2 p = origin + vec2(qt_TexCoord0.x, -qt_TexCoord0.y) * span;
    vec2 across1, across2, head, weight;
    float d[5];
    float aa = 0.7 * px;

    // The shadow, a little down and to the right.
    partsAt(p - vec2(9.0, -13.0), across1, across2, head, weight, d);
    float below = min(min(d[0], d[1]), min(d[2], min(d[3], d[4])));
    float shade = 0.44 * smoothstep(9.0, -5.0, below);

    partsAt(p, across1, across2, head, weight, d);
    float all = min(min(d[0], d[1]), min(d[2], min(d[3], d[4])));

    vec2 q = p - kPivot;
    float r = length(q);
    vec3 m = vec3(metal);
    vec3 c = m * (0.55 + 0.55 * pow(abs(cos(atan(q.y, q.x) - 1.9)), 2.0));
    c = mix(c, m * 0.55, smoothstep(aa, -aa, abs(r - 22.0) - 0.8));

    vec2 up = normalize(kElbow - kPivot);
    float n1 = dot(across1, vec2(-up.y, up.x)) / 4.6;
    float t1 = (n1 - 0.35) / 0.34;
    c = mix(c, m * (0.55 + 0.95 * exp(-t1 * t1)), smoothstep(aa, -aa, d[0]));
    vec2 on = normalize(kTip - kElbow);
    float n2 = dot(across2, vec2(-on.y, on.x)) / 4.6;
    float t2 = (n2 + 0.35) / 0.34;
    c = mix(c, m * (0.55 + 0.95 * exp(-t2 * t2)), smoothstep(aa, -aa, d[1]));

    c = mix(c, vec3(0.035) + vec3(0.10) * smoothstep(10.0, -10.0, weight.x + weight.y), smoothstep(aa, -aa, d[3]));
    c = mix(c, vec3(0.030) + vec3(0.09) * smoothstep(4.0, 10.0, head.y), smoothstep(aa, -aa, d[2]));
    c = mix(c, pow(lug.rgb, vec3(2.2)), smoothstep(aa, -aa, roundedBox(head - vec2(27.0, 0.0), vec2(4.0, 10.0), 2.0)));
    c = mix(c, m * 1.1, smoothstep(aa, -aa, r - 9.0));

    float solid = smoothstep(aa, -aa, all);
    vec3 colour = clamp(pow(max(c, 0.0), vec3(1.0 / 2.2)), 0.0, 1.0);
    float a = solid + shade * (1.0 - solid);
    fragColor = vec4(colour * solid, a) * qt_Opacity;
}
