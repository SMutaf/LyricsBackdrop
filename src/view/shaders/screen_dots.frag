#version 440

// A board of round lamps, one for each square of the screen. What it says is two
// small pictures, the old and the new, and the new is swept in across the board.
// The lamps that are out still show, very small, and a ring runs out through them
// with the drum.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 ground;
    vec4 lit;
    vec2 dots;
    vec2 room;
    float grain;
    float age;
    // From which side it is swept.
    float side;
    float showSmall;
    // Seconds since the drum, and how hard it was hit.
    float hit;
    float loud;
};

layout(binding = 1) uniform sampler2D now;
layout(binding = 2) uniform sampler2D was;
layout(binding = 3) uniform sampler2D small;

// The middle of the four pixels by four a lamp stands for.
float cell(sampler2D picture, vec2 at) {
    vec2 q = 0.25 / dots;
    return 0.25 * (texture(picture, at + vec2(-q.x, -q.y)).a + texture(picture, at + vec2(q.x, -q.y)).a
                   + texture(picture, at + vec2(-q.x, q.y)).a + texture(picture, at + q).a);
}

void main() {
    vec2 lamp = floor(qt_TexCoord0 * dots);
    vec2 middle = (lamp + 0.5) / dots;
    vec2 pitch = room / dots;
    float p = min(pitch.x, pitch.y);

    float u = side > 0.5 ? middle.x : 1.0 - middle.x;
    float come = smoothstep(0.0, 1.0, clamp((age - u * 0.22) / 0.16, 0.0, 1.0));
    float v = mix(cell(was, middle), cell(now, middle), come);
    v = max(v, 0.5 * showSmall * step(0.5, texture(small, middle).a));

    float far = length((middle - 0.5) * room);
    float ring = exp(-pow((far - hit * 2300.0) / 95.0, 2.0)) * exp(-hit * 2.6) * loud;

    bool on = v > 0.06;
    float r = on ? min(p * 0.49, p * 0.48 * sqrt(v) + ring) : 1.2 + 3.4 * ring;
    float d = length(qt_TexCoord0 * room - middle * room);
    float cover = clamp(0.5 + (r - d) / grain, 0.0, 1.0) * (on ? 1.0 : 0.24);

    fragColor = vec4(mix(ground.rgb, lit.rgb, cover), 1.0) * qt_Opacity;
}
