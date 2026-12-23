#version 440

// Ribbed glass. What is far behind it is cut into strips; the line is brought up
// to it, and against the glass it can be read.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 ground;
    vec4 ink;
    vec4 glow;
    vec2 room;
    // The one patch of colour that wanders behind it all.
    vec2 patchAt;
    // How far off the line still is, and how much of it is there.
    float deep;
    float shown;
};

layout(binding = 1) uniform sampler2D words;

const float kRib = 48.0;

void main() {
    vec2 p = qt_TexCoord0 * room;
    // Counted from the middle, so that the ribs are the same on both sides.
    float s = (fract((p.x - room.x * 0.5) / kRib) - 0.5) * 2.0;
    float bend = s * (0.35 + 0.65 * s * s);

    float word = 0.0;
    if (deep < 0.002) {
        // Up against the glass there is nothing to soften, and it stays there.
        word = texture(words, (p - vec2(bend * 5.0, 0.0)) / room).a;
    } else {
        for (int i = 0; i < 9; ++i) {
            float j = (float(i) - 4.0) / 4.0;
            vec2 q = p + vec2(-bend * (deep * 230.0 + 5.0) + j * deep * 46.0, j * deep * 20.0);
            word += textureLod(words, q / room, deep * 4.0).a;
        }
        word /= 9.0;
    }
    word *= shown;

    float r = length(vec2(p.x - bend * 190.0, p.y) - patchAt);
    vec3 colour = mix(ground.rgb, glow.rgb, (1.0 - smoothstep(180.0, 470.0, r)) * 0.92);
    colour = mix(colour, ink.rgb, word);
    // Each rib is lit on one side and dark on the other.
    colour *= 1.0 - 0.10 * smoothstep(0.55, 1.0, s);
    colour += 0.10 * (1.0 - smoothstep(-0.98, -0.72, s)) * (1.0 - word * 0.6);
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
