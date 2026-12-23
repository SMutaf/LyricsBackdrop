#version 440

// Letters that show what is behind them rather than a colour of their own.
//
// The mask is the words, drawn in any colour; only its coverage is used.
// Where it covers, the wallpaper under the words is shown either lifted, so
// the letters read as windows cut into a plate, or turned inside out,
// so the words are always the opposite of whatever they are over. A window
// onto a wallpaper as dark as the plate is lit until it stands apart from it,
// and one as light as a light plate is shaded, in the wallpaper's own tint. Where
// turning it over would leave the letters hardly apart from the wallpaper,
// as on a mid grey, they are pushed to whichever of near black or near
// white stands out more.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // 0 shows the wallpaper lifted, 1 shows it inverted.
    float mode;
    // How much the wallpaper is brightened in the first mode.
    float lift;
    // What the windows are cut into.
    vec4 plate;
};

layout(binding = 1) uniform sampler2D ground;
layout(binding = 2) uniform sampler2D mask;

void main() {
    float cover = texture(mask, qt_TexCoord0).a;
    vec3 behind = texture(ground, qt_TexCoord0).rgb;
    const vec3 luma = vec3(0.299, 0.587, 0.114);

    vec3 colour;
    if (mode < 0.5) {
        colour = clamp(behind * lift + vec3(0.06), 0.0, 1.0);
        const float apart = 0.6;
        float light = dot(colour, luma);
        float under = dot(plate.rgb, luma);
        if (under < 0.5) {
            float wanted = min(under + apart, 0.97);
            if (light < wanted) {
                colour = mix(colour, vec3(1.0), (wanted - light) / (1.0 - light));
            }
        } else {
            float wanted = max(under - apart, 0.05);
            if (light > wanted) {
                colour *= wanted / light;
            }
        }
    } else {
        colour = vec3(1.0) - behind;
        if (abs(dot(colour - behind, luma)) < 0.25) {
            colour = dot(behind, luma) > 0.5 ? vec3(0.06) : vec3(0.96);
        }
    }

    float a = cover * qt_Opacity;
    fragColor = vec4(colour * a, a);
}
