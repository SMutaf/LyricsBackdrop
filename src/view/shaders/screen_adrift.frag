#version 440

// A line of words with a soft shadow round it. As it goes it loses its edges first and
// is thin air after.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // How far it has gone.
    float gone;
    // The size of the letters beside the room they are drawn in, and in pixels.
    vec2 em;
    float pixels;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    // Round about in a spiral, each time as far on as leaves no two in a line.
    float fine = log2(max(1.0, pixels * 0.09)), far = 0.075 * gone, mist = log2(max(1.0, pixels * far * 0.8));
    // Most of the room is empty, and is seen to be from a much smaller copy.
    if (textureLod(source, qt_TexCoord0, fine + 3.0).a < 0.004) {
        fragColor = vec4(0.0);
        return;
    }
    float dark = 0.0;
    vec4 word = gone > 0.0 ? vec4(0.0) : textureLod(source, qt_TexCoord0, 0.0);
    for (int i = 0; i < 9; ++i) {
        float n = (float(i) + 0.5) / 9.0, a = float(i) * 2.3999632;
        vec2 way = vec2(cos(a), sin(a)) * sqrt(n) * em;
        dark += textureLod(source, qt_TexCoord0 + way * 0.30 - vec2(0.0, 0.03) * em, fine).a * (1.0 - 0.7 * n);
        if (gone > 0.0) { word += textureLod(source, qt_TexCoord0 + way * far, mist) / 9.0; }
    }
    dark = min(1.0, dark / 9.0 * 1.5) * 0.62;
    fragColor = (word + vec4(0.0, 0.0, 0.0, dark * (1.0 - word.a))) * (1.0 - gone) * qt_Opacity;
}
