#version 440

// A word that goes with the smoke: drawn out the way it flies while it is fast, hidden by
// the smoke in front of it as it comes out, and over the smoke in the colour it can be
// read in there.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float shade;
    // How far it has flown while the picture was taken, in the room it is drawn in.
    vec2 flown;
    // The size of the letters beside that room, and in pixels.
    vec2 em;
    float pixels;
    // How much the smoke in front still hides it.
    float veil;
    vec3 ink;
    vec3 over;
    // Where on the display its first corner is, and its two sides from there.
    vec2 corner;
    vec2 along;
    vec2 down;
};

layout(binding = 1) uniform sampler2D source;
layout(binding = 2) uniform sampler2D worked;

void main() {
    float word = 0.0;
    if (dot(flown, flown) > 1e-7) {
        // As many as it takes for them not to be told apart, each as soft as its step is long.
        float way = length(flown / em) * pixels;
        int many = int(clamp(way / 9.0, 3.0, 9.0));
        float mist = log2(max(1.0, way / float(many)));
        for (int i = 0; i < many; ++i) {
            word += textureLod(source, qt_TexCoord0 - flown * (float(i) / float(many - 1)), mist).a / float(many);
        }
        // Light that has fallen on one place for part of the time still marks it.
        word = (1.0 - pow(0.05, word)) / 0.95;
    } else {
        word = textureLod(source, qt_TexCoord0, 0.0).a;
    }

    float dark = 0.0;
    if (shade > 0.0) {
        float far = log2(max(8.0, pixels * 0.10));
        dark = textureLod(source, qt_TexCoord0, far).a * 0.55 + textureLod(source, qt_TexCoord0, far + 1.0).a * 0.65;
        vec2 rim = smoothstep(vec2(0.0), vec2(0.16), min(qt_TexCoord0, 1.0 - qt_TexCoord0) / em);
        dark = min(1.0, dark) * shade * rim.x * rim.y;
    }

    vec4 smoke = textureLod(worked, corner + along * qt_TexCoord0.x + down * qt_TexCoord0.y, 0.0);
    float seen = 1.0 - veil * smoke.b;
    word *= seen;
    dark *= seen;
    vec3 own = mix(ink, over, smoothstep(0.30, 0.70, smoke.g));
    fragColor = vec4(own * word, word + dark * (1.0 - word)) * qt_Opacity;
}
