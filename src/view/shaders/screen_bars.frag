#version 440
#extension GL_GOOGLE_include_directive : require

// Nine strips crossing the screen, every other one from the other side. What a
// strip has passed shows the new line, what it has yet to reach the old one. Words that
// come one by one are driven in along the strips, a slice from either side by turns.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 ground;
    vec4 ink;
    vec4 strips;
    // The stage in units, and how large a pixel of the screen is in them.
    vec2 room;
    float grain;
    // Seconds since the new line set out, and how much the music has the screen.
    float age;
    float rest;
    // How loud each strip is.
    vec4 low;
    vec4 middle;
    float last;
    vec4 told;
    vec4 late;
};

layout(binding = 1) uniform sampler2D now;
layout(binding = 2) uniform sampler2D was;

const float kStrips = 9.0;
// How long a slice of a word is on its way, and how much later than the first the last sets off.
const float kTakes = 0.26;
const float kApart = 0.13;

#include "sung.glsl"

float inOut(float x) {
    x = clamp(x, 0.0, 1.0);
    return x < 0.5 ? 4.0 * x * x * x : 1.0 - pow(-2.0 * x + 2.0, 3.0) / 2.0;
}

// How much of this pixel lies between the two, in units.
float between(float x, float from, float to) {
    return clamp((min(x + grain * 0.5, to) - max(x - grain * 0.5, from)) / grain, 0.0, 1.0);
}

// The slice in this strip of the word that is sung at one.x and came one.y ago.
float driven(vec2 one, vec2 at, float side, float after) {
    float u = clamp((one.y - after) / kTakes, 0.0, 1.0);
    if (one.y >= kTakes + kApart || u <= 0.0) { return 0.0; }
    return only(texture(now, vec2(at.x - side * room.x * 0.62 * pow(1.0 - u, 3.0), at.y) / room), one.x);
}

void main() {
    vec2 at = qt_TexCoord0 * room;
    float tall = room.y / kStrips;
    float strip = clamp(floor(at.y / tall), 0.0, kStrips - 1.0);
    float down = at.y - strip * tall;

    // Counted from the side this one comes from.
    bool right = mod(strip, 2.0) > 0.5;
    float x = right ? room.x - at.x : at.x;

    float u = (age - 0.03 * mod(strip * 4.0, kStrips)) / 0.62;
    float head = room.x * inOut(u / 0.6);
    float tail = room.x * inOut((u - 0.4) / 0.6);

    float passed = between(x, -10.0, tail);
    vec4 here = texture(now, qt_TexCoord0);
    float coming = max(only(here, late.x) * step(late.y, kTakes + kApart), only(here, late.z) * step(late.w, kTakes + kApart));
    float side = right ? 1.0 : -1.0, after = kApart * mod(strip * 4.0, kStrips) / (kStrips - 1.0);
    float word = (here.a - coming) * step(0.0, since(here, told));
    word = max(word, max(driven(late.xy, at, side, after), driven(late.zw, at, side, after)));
    float cover = mix(texture(was, qt_TexCoord0).a, word, passed);

    float loud = strip < 4.0 ? low[int(strip)] : (strip < 8.0 ? middle[int(strip) - 4] : last);
    float stub = mix(14.0 + 84.0 * loud, 60.0 + room.x * 0.66 * loud, rest);
    float solid = max(between(x, tail, head), between(x, -10.0, stub)) * between(down, 3.0, tall - 3.0);
    // Under a strip there are no words, old or new.
    float under = between(x, tail, head);
    cover = max(cover * (1.0 - under), solid);

    vec3 colour = mix(ink.rgb, strips.rgb, solid / max(cover, 0.001));
    fragColor = vec4(mix(ground.rgb, colour, cover), 1.0) * qt_Opacity;
}
