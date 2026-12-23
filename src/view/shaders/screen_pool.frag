#version 440

// The line lies on the bottom of a pool. A drop falls for each one, and its ring
// takes the last line away as it widens and leaves the next.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 room;
    // Where the drop fell, how far its ring has got and how strong it still is.
    vec2 drop;
    float grain;
    float front;
    float force;
    float time;
};

layout(binding = 1) uniform sampler2D now;
layout(binding = 2) uniform sampler2D was;

void main() {
    vec2 p = qt_TexCoord0 * room, d = p - drop;
    float r = length(d), behind = (r - front) / 150.0;
    float ring = exp(-behind * behind) * force;
    vec2 push = d / max(r, 1.0) * cos((r - front) / 26.0) * ring * 34.0;

    float s = time * 0.55;
    push += vec2(sin(p.y / 92.0 + s * 2.1) + sin((p.x + p.y) / 143.0 - s * 1.7),
                 cos(p.x / 105.0 + s * 1.6) + sin((p.x - p.y) / 128.0 + s * 2.3)) * 1.9;
    vec2 q = p + push;
    float word = mix(texture(was, q / room).a, texture(now, q / room).a, smoothstep(-20.0, 20.0, front - r));

    vec2 seam = abs(fract((q - room * 0.5) / 135.0 + 0.5) - 0.5) * 135.0;
    float grout = 1.0 - smoothstep(1.6, 1.6 + grain * 1.5, min(seam.x, seam.y));
    // The net of light the surface throws on the bottom.
    vec2 k = q / 190.0;
    float net = 0.0;
    for (int i = 0; i < 3; ++i) {
        k += vec2(sin(k.y * 1.7 + s + float(i) * 2.0), cos(k.x * 1.5 - s * 0.8 + float(i))) * 0.55;
        float line = 1.0 - abs(sin(k.x * 1.3 + k.y)), square = line * line;
        net += square * square * square * line;
    }

    vec3 colour = mix(vec3(0.55, 0.87, 0.87), vec3(0.36, 0.74, 0.80), qt_TexCoord0.y);
    colour = mix(colour, vec3(0.72, 0.94, 0.93), grout * 0.34) + net * 0.038;
    colour = mix(colour, vec3(0.02, 0.24, 0.36) + net * 0.02, word);
    colour += ring * 0.20 * cos((r - front) / 26.0 + 1.1);
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
