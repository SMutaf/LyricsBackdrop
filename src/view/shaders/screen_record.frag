#version 440

// A record under a lamp with the cover for its label. The label goes round and the
// light stays where it is. Drawn from the numbers, so it is sharp at any size, however
// small the cover is.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 shine;
    // The label where there is no cover.
    vec4 plain;
    // How wide and high the cover is, or nothing.
    vec2 shape;
    float radius;
    float label;
    // One pixel of the screen, in units.
    float grain;
    // How far round it is, in radians.
    float turn;
};

layout(binding = 1) uniform sampler2D cover;

const float kGroove = 2.6;

float inside(float edge, float r) { return clamp(0.5 + (edge - r) / grain, 0.0, 1.0); }
float line(float at, float r) { return exp(-pow((r - at) / max(1.6, grain), 2.0)); }

void main() {
    vec2 p = (qt_TexCoord0 - 0.5) * 2.0 * radius;
    float r = length(p);
    float across = (r - label) / (radius - label);

    // The grooves, which would turn to rings that are not there if they were drawn
    // finer than the screen is, and end before the label and before the edge.
    float fine = 1.0 - smoothstep(0.3, 0.55, grain / kGroove);
    float cut = mix(0.5, 0.5 + 0.5 * cos(r * 6.2831853 / kGroove), fine);
    float cut_in = smoothstep(label + 22.0, label + 28.0, r) * (1.0 - smoothstep(radius - 16.0, radius - 12.0, r));
    float loud = 0.55 + 0.25 * sin(r * 0.31) + 0.2 * sin(r * 0.083 + 1.3);
    // Between one song and the next.
    float gap = line(label + 0.34 * (radius - label), r) + line(label + 0.55 * (radius - label), r)
              + line(label + 0.78 * (radius - label), r);
    float v = 0.045 + 0.055 * cut * loud * cut_in * (1.0 - min(1.0, gap));

    float a = atan(p.y, p.x) + 0.12;
    float fan = 0.25 * pow(max(cos(a), 0.0), 16.0) + 0.2 * pow(max(-cos(a), 0.0), 16.0);
    fan *= mix(0.62, 0.7 + 0.6 * cut * loud, cut_in) * (1.0 - 0.6 * min(1.0, gap)) * smoothstep(0.0, 0.05, across);
    vec3 colour = vec3(v, v, v * 1.08) + shine.rgb * fan;
    colour += 0.15 * line(radius - 1.6, r);

    // The label, with the middle of the cover on it.
    float c = cos(turn), s = sin(turn);
    vec2 q = vec2(c * p.x + s * p.y, c * p.y - s * p.x) / (2.0 * label);
    bool there = shape.x > 0.0;
    float least = min(shape.x, shape.y);
    vec3 picture = texture(cover, 0.5 + q * (there ? least / shape : vec2(1.0))).rgb;
    colour = mix(colour, there ? picture : plain.rgb, inside(label, r));

    // And the hole.
    colour = mix(colour, colour * 0.75, inside(14.0, r));
    colour = mix(colour, vec3(0.04), inside(9.0, r));

    float on = inside(radius - 0.5 * grain, r) * qt_Opacity;
    fragColor = vec4(colour * on, on);
}
