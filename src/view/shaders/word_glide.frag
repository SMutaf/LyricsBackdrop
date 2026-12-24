#version 440

// Words passing by: a streak behind them as long as they are fast, and a
// light going over the letters. They come as white letters with a black shade
// or edge, and are coloured here.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // How far back the streak reaches, as a share of the width, below nothing
    // to the left; and where along the words the light is, from their middle.
    float smear;
    float light;

    // How wide the stage is and where on it the words begin.
    float across;
    float begins;

    vec2 size;
    vec4 dim;
    vec4 ink;
    vec4 spark;
    vec4 shade;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    vec2 uv = qt_TexCoord0;
    vec4 here = texture(source, uv);
    float letters = here.r;
    float under = here.a - here.r;

    // The streak: the same letters a little further along, again and again.
    float moving = min(1.0, abs(smear) * size.x / 24.0);
    if (moving > 0.001) {
        float trail = 0.0;
        float jitter = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453);
        for (int i = 1; i <= 14; ++i) {
            float back = (float(i) - jitter * 0.9) / 14.0;
            trail += texture(source, uv - vec2(smear * back, 0.0)).r * (1.0 - 0.45 * back);
        }
        trail /= 14.0;
        letters = max(letters * (1.0 - 0.2 * moving), min(1.0, trail * 1.15) * moving);
        under *= 1.0 - moving;
    }

    // The light, a slanting band.
    vec2 from = (uv - 0.5) * size - vec2(light, 0.0);
    float along = abs(dot(from, vec2(380.0, 80.0)) / (380.0 * 380.0 + 80.0 * 80.0));
    vec3 colour = mix(ink.rgb, dim.rgb, smoothstep(0.08, 0.5, along));
    colour = mix(spark.rgb, colour, smoothstep(0.0, 0.08, along));

    float stage = begins + uv.x * size.x;
    float seen = smoothstep(0.0, 70.0, stage) * smoothstep(0.0, 70.0, across - stage);

    float alpha = letters + under * (1.0 - letters);
    fragColor = vec4(colour * letters + shade.rgb * under * (1.0 - letters), alpha) * seen * qt_Opacity;
}
