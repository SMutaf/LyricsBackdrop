#version 440

// A cover printed in two inks on coloured paper, in dots large enough to be seen: the
// loud ink in its middle tones and the dark one over it in its shadows, each on a
// grid turned its own way. A picture too small to be shown this large is not missed
// in it, since nobody looks for more in a print than its dots can say.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 paper;
    vec4 loud;
    vec4 dark;
    vec2 room;
    // From one dot to the next, and one pixel of the screen, in units.
    float pitch;
    float grain;
};

layout(binding = 1) uniform sampler2D source;
layout(binding = 2) uniform sampler2D levels;

// How light the print is there. Half as the cover is and half by its place among the
// rest of it, so that a cover that is nearly all night is not nearly all ink.
float light(vec2 uv) {
    float l = dot(texture(source, clamp(uv, 0.0, 1.0)).rgb, vec3(0.299, 0.587, 0.114));
    vec3 found = texture(levels, vec2((l * 15.0 + 0.5) / 16.0, 0.5)).rgb;
    return 0.5 * clamp((l - found.g) / max(0.08, found.b - found.g), 0.0, 1.0) + 0.5 * found.r;
}

// How much of the paper an ink covers: full at first and less by so much with the light.
float ink(vec2 at, vec2 way, float full, float less) {
    mat2 turned = mat2(way.x, -way.y, way.y, way.x);
    vec2 grid = turned * at / pitch, corner = floor(grid - 0.5) + 0.5;
    float on = 0.0;
    // A dot grows past its own cell but never past the next one.
    for (int y = 0; y < 2; ++y) {
        for (int x = 0; x < 2; ++x) {
            vec2 middle = corner + vec2(float(x), float(y));
            float much = clamp(full - less * light(transpose(turned) * middle * pitch / room + 0.5), 0.0, 1.0);
            float r = 0.78 * pitch * sqrt(much);
            on = max(on, step(0.6, r) * clamp(0.5 + (r - length(grid - middle) * pitch) / grain, 0.0, 1.0));
        }
    }
    // Dots finer than the screen are only the tone they stand for.
    float tone = min(1.0, 1.9 * clamp(full - less * light(at / room + 0.5), 0.0, 1.0));
    return mix(tone, on, smoothstep(2.2, 4.5, pitch / grain));
}

void main() {
    vec2 at = (qt_TexCoord0 - 0.5) * room;
    float first = ink(at, vec2(0.2588, 0.9659), 1.05, 1.1);
    float second = ink(at, vec2(0.7071, 0.7071), 0.92, 1.75);
    vec3 colour = paper.rgb * mix(vec3(1.0), loud.rgb, first) * mix(vec3(1.0), dark.rgb, second);
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
