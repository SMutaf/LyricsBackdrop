#version 440

// The cover as a frame of film: the light in it spreading a little, the
// shadows leaning to blue, darker towards the corners and the foot, where the
// words go, and the film's own grain over it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
};

layout(binding = 1) uniform sampler2D picture;

vec3 toLight(vec3 c) { return pow(max(c, 0.0), vec3(2.2)); }
float brightness(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

void main() {
    vec2 t = qt_TexCoord0;
    vec3 c = toLight(texture(picture, t).rgb);
    vec3 wide = vec3(0.0);
    for (int i = 0; i < 12; ++i) {
        float a = float(i) * 2.39996323;
        float r = sqrt((float(i) + 0.5) / 12.0) * 0.07;
        wide += toLight(textureLod(picture, t + r * vec2(cos(a), sin(a) * size.x / size.y), 5.0).rgb);
    }
    c += max(wide / 12.0 - 0.25, 0.0) * 0.38;

    float bright = brightness(c);
    c = mix(c, vec3(bright) * vec3(0.55, 0.85, 1.15), 0.16 * smoothstep(0.35, 0.0, bright));
    c = max(mix(vec3(brightness(c)), c, 0.92), 0.0);

    vec2 p = (t - 0.5) * vec2(1160.0, 1160.0 * size.y / size.x);
    c *= mix(1.06, 0.30, smoothstep(0.45, 1.35, length(p / vec2(700.0, 330.0))));
    c *= mix(1.0, 0.16, smoothstep(-40.0, 185.0, p.y));

    // Under the words no brighter than they read on, whatever the picture.
    float under = smoothstep(20.0, 110.0, p.y);
    bright = brightness(c);
    float kept = 0.13 * (1.0 - exp(-bright / 0.13));
    c *= mix(1.0, kept / max(bright, 1e-4), under);

    c += (hash(gl_FragCoord.xy) + hash(gl_FragCoord.yx + 41.0) - 1.0) * 0.027 * (0.25 + sqrt(max(brightness(c), 0.0)));
    fragColor = vec4(clamp(pow(max(c, 0.0), vec3(1.0 / 2.2)), 0.0, 1.0), 1.0) * qt_Opacity;
}
