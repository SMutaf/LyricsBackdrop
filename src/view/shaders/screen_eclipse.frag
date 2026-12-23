#version 440

// Black letters off a black wall, and a light behind them. What is seen of it is
// what gets round their edges, and it moves slowly from one side to the other. On a
// white wall the letters are white as well, and the light darkens it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 light;
    vec2 room;
    float grain;
    // Whether the wall is the white one.
    float white;
    // How far the light is on, and how far off the letters it stands.
    float lit;
    vec2 away;
};

layout(binding = 1) uniform sampler2D words;
layout(binding = 2) uniform sampler2D soft;
layout(binding = 3) uniform sampler2D wide;

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

void main() {
    vec2 off = away / room;
    float letter = texture(words, qt_TexCoord0).a;
    float much = lit * (texture(soft, qt_TexCoord0 - off).a * 0.70
                         + texture(wide, qt_TexCoord0 - off * 1.7).a
                         + texture(wide, qt_TexCoord0 - off * 3.0).a * 0.85);
    vec3 colour;
    if (white > 0.5) {
        float dark = 1.0 - exp(-(much * much * 1.15 + pow(much, 4.0) * 0.5) * 1.5);
        colour = mix(vec3(1.0), light.rgb, dark * (1.0 - letter));
    } else {
        // Where there is most of it, it is nearly white.
        colour = light.rgb * much * much * 1.15 + pow(light.rgb, vec3(0.158)) * pow(much, 4.0) * 0.5;
        colour = (1.0 - exp(-colour * 1.5)) * (1.0 - letter);
    }
    // A little noise, or so slow a fade shows its steps.
    colour += (hash(qt_TexCoord0 * room / grain) - 0.5) / 200.0;
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
