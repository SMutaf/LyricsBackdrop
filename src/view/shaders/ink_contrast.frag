#version 440

// Ink that answers the wallpaper under it.
//
// The ink is drawn once as white and nothing else: how much ink there is
// at each place, and no colour. This gives it its colour from what is
// behind that place -- light where the wallpaper is dark, dark where it is
// light -- so on a picture that is half sky and half shadow a strand goes
// from one to the other as it crosses.
//
// The wallpaper is read from a small copy of it, which is already soft.
// Read sharp, a busy picture would turn the ink over pixel by pixel into a
// speckle; read soft, it turns over where the picture does.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // The ink over a dark ground, and over a light one.
    vec4 light;
    vec4 dark;
};

layout(binding = 1) uniform sampler2D source;
layout(binding = 2) uniform sampler2D ground;

void main() {
    vec4 ink = texture(source, qt_TexCoord0);
    float alpha = ink.a;

    if (alpha <= 0.001) {
        fragColor = vec4(0.0);
        return;
    }

    vec4 behind = texture(ground, qt_TexCoord0);

    // A ground that is not there at all is no ground, which is dark.
    float lightness = dot(behind.rgb, vec3(0.2126, 0.7152, 0.0722));
    float turned = smoothstep(0.42, 0.62, lightness);

    vec3 colour = mix(light.rgb, dark.rgb, turned);

    fragColor = vec4(colour * alpha, alpha) * qt_Opacity;
}
