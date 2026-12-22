#version 440

// What is behind words written straight onto the wallpaper: the wallpaper
// itself, out of focus and in its own deep colour, coming and going with no
// edge anywhere. However light it is there, it is held dark enough for white
// words to be read on it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // How far the blur reaches, as shares of the picture.
    vec2 reach;
    vec4 deep;
    float amount;
    // Where it has come in by and where it starts to go, across and down.
    vec4 held;
    float most;
    // How many pixels across the picture is.
    float across;
};

layout(binding = 1) uniform sampler2D source;

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

void main() {
    vec2 u = qt_TexCoord0;
    vec3 c = vec3(0.0);
    float all = 0.0;
    // Each look at it takes in as much as lies between it and the next.
    float level = log2(max(1.0, reach.x * across * 0.42));
    for (int i = 0; i < 24; ++i) {
        float r = sqrt((float(i) + 0.5) / 24.0);
        float a = float(i) * 2.39996;
        float w = exp(-r * r * 1.6);
        c += w * textureLod(source, clamp(u + r * reach * vec2(cos(a), sin(a)), vec2(0.0), vec2(1.0)), level).rgb;
        all += w;
    }
    c /= all;
    float grey = dot(c, vec3(0.2126, 0.7152, 0.0722));
    c = max(mix(vec3(grey), c, 1.5), 0.0) * 0.9;
    c = mix(c, deep.rgb, amount);

    float bright = dot(pow(c, vec3(2.2)), vec3(0.2126, 0.7152, 0.0722));
    c *= pow(min(1.0, most / max(bright, 1e-4)), 1.0 / 2.2);

    float on = smoothstep(0.0, held.x, u.x) * (1.0 - smoothstep(held.y, 1.0, u.x))
               * smoothstep(0.0, held.z, u.y) * (1.0 - smoothstep(held.w, 1.0, u.y));
    c += (hash(gl_FragCoord.xy) - 0.5) / 255.0;
    fragColor = vec4(clamp(c, 0.0, 1.0) * on, on) * qt_Opacity;
}
