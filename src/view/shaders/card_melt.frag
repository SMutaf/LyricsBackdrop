#version 440

// The cover as the top of a card, melting into the card's own dark tone: its
// picture goes out of focus and then away towards the foot, where the words
// are, and is held no brighter there than white words read on.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    vec4 tone;
};

// The cover, as wide as the card and square.
layout(binding = 1) uniform sampler2D picture;

vec3 toLight(vec3 c) { return pow(max(c, 0.0), vec3(2.2)); }
float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

void main() {
    vec2 t = qt_TexCoord0;
    // Up from the cover's own foot, as a share of its height.
    float up = 1.0 - t.y * size.y / size.x;
    vec2 uv = vec2(t.x, clamp(1.0 - up, 0.002, 0.998));

    vec3 c = toLight(texture(picture, uv).rgb);
    float gone = smoothstep(0.36, 0.08, up);
    if (gone > 0.0) {
        vec3 wide = vec3(0.0);
        for (int i = 0; i < 12; ++i) {
            float a = float(i) * 2.39996323;
            float r = sqrt((float(i) + 0.5) / 12.0) * 0.08 * gone;
            wide += toLight(textureLod(picture, clamp(uv + r * vec2(cos(a), sin(a)), 0.01, 0.99), 4.5 * gone).rgb);
        }
        c = mix(c, wide / 12.0, smoothstep(0.0, 0.3, gone));
    }

    vec3 ground = toLight(tone.rgb) * (1.25 - 0.5 * t.y);
    c = mix(ground, c, smoothstep(-0.02, 0.42, up));

    float under = smoothstep(0.40, 0.24, up);
    float bright = dot(c, vec3(0.2126, 0.7152, 0.0722));
    float kept = 0.11 * (1.0 - exp(-bright / 0.11));
    c *= mix(1.0, kept / max(bright, 1e-4), under);

    vec3 colour = pow(max(c, 0.0), vec3(1.0 / 2.2)) + (hash(gl_FragCoord.xy) - 0.5) / 160.0;
    fragColor = vec4(clamp(colour, 0.0, 1.0), 1.0) * qt_Opacity;
}
