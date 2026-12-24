#version 440

// A cloth pegged up by its top edge: the edge sagging a little, the foot
// waving, and soft folds going down it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // Where the wave of its foot is, from minus one to one, and how wide a
    // pixel of the screen is here, for an even edge.
    float wave;
    float soft;

    vec2 size;
    vec4 colour;
};

void main() {
    vec2 at = qt_TexCoord0 * size;
    float x = (at.x - 4.0) / max(1.0, size.x - 8.0);

    float top = 5.0 + 5.0 * x * (1.0 - x) * 2.0;
    float foot = size.y - 11.0 + 3.5 * sin((x - 0.5) * 6.2832) + 2.5 * wave * sin((x + 0.15) * 6.2832);
    float lean = wave * 1.4 * qt_TexCoord0.y;
    float left = 4.0 + lean;
    float right = size.x - 4.0 + lean;

    float inside = clamp((at.x - left) / soft + 0.5, 0.0, 1.0) * clamp((right - at.x) / soft + 0.5, 0.0, 1.0)
                   * clamp((at.y - top) / soft + 0.5, 0.0, 1.0) * clamp((foot - at.y) / soft + 0.5, 0.0, 1.0);

    // The folds, deeper towards the foot.
    float fold = sin(x * 8.5 + wave * 0.5) * 0.6 + sin(x * 17.0 - wave * 0.8) * 0.4;
    float light = 1.0 + fold * 0.075 * (0.35 + 0.65 * qt_TexCoord0.y) - 0.05 * smoothstep(0.75, 1.0, qt_TexCoord0.y);

    fragColor = vec4(clamp(colour.rgb * light, 0.0, 1.0), 1.0) * colour.a * inside * qt_Opacity;
}
