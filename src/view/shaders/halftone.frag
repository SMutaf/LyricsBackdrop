#version 440

// A picture printed the way a newspaper prints one: one ink, in dots on a
// grid turned forty-five degrees, each dot as large as the picture is dark
// where it sits, on the paper's own colour.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    vec2 size;
    float pitch;
    vec4 ink;
    vec4 paper;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    vec2 at = qt_TexCoord0 * size;

    // Onto the turned grid and back, to find the middle of this dot.
    const float c = 0.70710678;
    mat2 turn = mat2(c, -c, c, c);
    vec2 turned = turn * at;
    vec2 middle = (floor(turned / pitch) + 0.5) * pitch;
    vec2 back = transpose(turn) * middle;

    vec4 picture = texture(source, clamp(back / size, vec2(0.0), vec2(1.0)));
    vec3 rgb = picture.a > 0.001 ? picture.rgb / picture.a : vec3(1.0);
    float dark = 1.0 - dot(rgb, vec3(0.299, 0.587, 0.114));

    // A dot covering a share of its cell as large as the dark: its radius
    // goes as the square root, and it may grow past the cell to close up
    // the shadows.
    float radius = pitch * 0.75 * sqrt(clamp(dark * 1.1, 0.0, 1.0));
    float away = length(turned - middle);
    float dot_ = 1.0 - smoothstep(radius - 0.7, radius + 0.7, away);

    fragColor = mix(paper, ink, dot_) * qt_Opacity;
}
