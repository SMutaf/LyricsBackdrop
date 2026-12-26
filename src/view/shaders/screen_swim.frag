#version 440

// A word in water: its edges sway a little all the time, and it is out of focus as it is
// carried in and off. Behind it a soft shadow, so that it can be read over a light.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // How far it sways and how far out of focus it is, in sizes of its letters.
    float water;
    float soft;
    float time;
    float shade;
    // The size of the letters beside the room they are drawn in, and in pixels.
    vec2 em;
    float pixels;
    vec3 ink;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    vec2 q = qt_TexCoord0 / em;
    vec2 at = qt_TexCoord0 + water * em * vec2(sin(q.y * 5.0 + time * 1.3 + q.x), 0.7 * sin(q.x * 4.0 - time * 1.1));

    float word = 0.0;
    if (soft > 0.004) {
        float mist = max(0.0, log2(soft * pixels) - 1.0);
        for (int i = 0; i < 9; ++i) {
            float n = (float(i) + 0.5) / 9.0, a = float(i) * 2.3999632;
            word += textureLod(source, at + vec2(cos(a), sin(a)) * sqrt(n) * soft * em, mist).a / 9.0;
        }
    } else {
        word = textureLod(source, at, 0.0).a;
    }

    float far = log2(max(8.0, pixels * 0.10));
    float dark = textureLod(source, qt_TexCoord0, far).a * 0.55 + textureLod(source, qt_TexCoord0, far + 1.0).a * 0.65;
    // Nothing of it at the rim of what is drawn.
    vec2 rim = smoothstep(vec2(0.0), vec2(0.16), min(qt_TexCoord0, 1.0 - qt_TexCoord0) / em);
    dark = min(1.0, dark) * shade * rim.x * rim.y;

    fragColor = vec4(ink * word, word + dark * (1.0 - word)) * qt_Opacity;
}
