#version 440
#extension GL_GOOGLE_include_directive : require

// Paint sprayed on a wall through a stencil, from the left, and running down from
// the foot of the last row where it is thick.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 paint;
    vec4 wall;
    vec2 room;
    float grain;
    // How far across the can has gone, and how long ago it began.
    float come;
    float age;
    // The foot of the last row, where it runs from.
    float foot;
    float seed;
    vec4 told;
};

layout(binding = 1) uniform sampler2D painted;
// The stencil, in red.
layout(binding = 2) uniform sampler2D soft;
// And what of the paint got past it.
layout(binding = 3) uniform sampler2D wide;

#include "sung.glsl"

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

void main() {
    vec2 p = qt_TexCoord0 * room;
    vec3 at = texture(painted, qt_TexCoord0).rgb;
    float shown = smoothstep(0.0, 1.0, (come * (room.x + 580.0) - p.x) / 420.0);
    // Or it stops at each word as that comes.
    shown *= clamp(since(texture(wide, qt_TexCoord0), told) / 0.3, 0.0, 1.0);
    float ink = at.r * smoothstep(0.0, 0.55, shown - at.g * 0.4);

    // Each run sets out in its own time and goes its own way down.
    float cell = 47.0, id = floor(p.x / cell), h = hash(vec2(id, seed)), top = foot - 10.0;
    if (h > 0.52 && p.y > top) {
        float x = (id + 0.3 + 0.4 * hash(vec2(id, seed + 4.0))) * cell;
        vec4 above = texture(soft, vec2(x, top) / room);
        float held = step(0.6, above.r);
        float wet = max(min(age, since(above, told)) - 0.45 - 0.8 * hash(vec2(id, seed + 6.0)), 0.0), much = hash(vec2(id, seed + 8.0));
        float len = (70.0 + 240.0 * much * much) * (1.0 - exp(-wet * (0.35 + 0.5 * h)));
        float w = 4.6 + 4.0 * hash(vec2(id, seed + 2.0)), y = p.y - top;
        float d = y < len ? abs(p.x - x) - w * (0.72 + 0.28 * smoothstep(len - 60.0, len, y))
                          : length(vec2(p.x - x, y - len)) - w;
        ink = max(ink, held * step(1.0, len) * clamp(0.5 - d / grain, 0.0, 1.0) * 0.95);
    }
    // Dirt is darker than the wall, or lighter than a dark one.
    float dirt = dot(wall.rgb, vec3(0.30, 0.59, 0.11)) < 0.25 ? 0.058 : -0.058;
    fragColor = vec4(mix(wall.rgb + dirt * at.b, paint.rgb, ink), 1.0) * qt_Opacity;
}
