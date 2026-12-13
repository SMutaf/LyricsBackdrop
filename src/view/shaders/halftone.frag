#version 440

// A picture printed the way a newspaper prints one: one ink, in dots on a
// grid turned forty-five degrees, each dot as large as the picture is dark
// where it sits, on the paper's own colour.
//
// The tones are spread first, as a printer would set the levels before
// screening: the picture's own darkest and lightest are taken as black and
// paper, and its middle brought to half a dot. A cover that is nearly all
// shadow would otherwise print as a solid block of ink.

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

float lightness(vec2 uv) {
    vec4 picture = texture(source, uv);
    vec3 rgb = picture.a > 0.001 ? picture.rgb / picture.a : vec3(1.0);
    return dot(rgb, vec3(0.299, 0.587, 0.114));
}

void main() {
    // The picture's range, from a sparse grid of it.
    float lo = 1.0;
    float hi = 0.0;
    float sum = 0.0;
    for (int i = 0; i < 7; ++i) {
        for (int j = 0; j < 7; ++j) {
            float l = lightness((vec2(float(i), float(j)) + 0.5) / 7.0);
            lo = min(lo, l);
            hi = max(hi, l);
            sum += l;
        }
    }
    float span = max(hi - lo, 0.08);
    float middle_ = clamp((sum / 49.0 - lo) / span, 0.05, 0.95);
    // The power that takes the middle to one half.
    float lift = clamp(log(0.5) / log(middle_), 0.35, 1.6);

    vec2 at = qt_TexCoord0 * size;

    // Onto the turned grid and back, to find the middle of this dot.
    const float c = 0.70710678;
    mat2 turn = mat2(c, -c, c, c);
    vec2 turned = turn * at;
    vec2 middle = (floor(turned / pitch) + 0.5) * pitch;
    vec2 back = transpose(turn) * middle;

    float light = lightness(clamp(back / size, vec2(0.0), vec2(1.0)));
    light = pow(clamp((light - lo) / span, 0.0, 1.0), lift);
    float dark = 1.0 - light;

    // A dot covering a share of its cell as large as the dark: its radius
    // goes as the square root, and it may grow past the cell to close up
    // the shadows.
    float radius = pitch * 0.72 * sqrt(clamp(dark, 0.0, 1.0));
    float away = length(turned - middle);
    float dot_ = 1.0 - smoothstep(radius - 0.7, radius + 0.7, away);

    fragColor = mix(paper, ink, dot_) * qt_Opacity;
}
