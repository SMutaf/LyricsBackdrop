#version 440
#extension GL_GOOGLE_include_directive : require

// Letters drawn out to the edges of the screen like threads: above the first row
// and below the last, every point is the letters at one height, pulled. Each word has its
// own pulled as it comes.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 ground;
    vec4 ink;
    vec4 thread;
    vec2 room;
    // The heights the threads are drawn from, up and down.
    float up;
    float low;
    // How far towards the edge they have got, and how much is seen of it all.
    float far;
    float shown;
    vec4 told;
};

layout(binding = 1) uniform sampler2D words;

#include "sung.glsl"

void main() {
    float y = qt_TexCoord0.y * room.y;
    float from = clamp(y, up, low);
    vec4 end = texture(words, vec2(qt_TexCoord0.x, from / room.y));
    float tight = 1.0 - pow(1.0 - clamp(since(end, told) / 0.6, 0.0, 1.0), 4.0);
    float reach = (y < up ? up : room.y - low) * far * tight;
    float pulled = step(0.001, abs(y - from)) * step(abs(y - from), reach);

    vec3 colour = mix(ground.rgb, thread.rgb, sung(end, told, 0.06) * pulled * shown);
    // The letters themselves stay whole over the threads.
    colour = mix(colour, ink.rgb, sung(texture(words, qt_TexCoord0), told, 0.06) * shown);
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
