#version 440

// A picture seen only through the shapes cut for it. The sheet they are cut from
// throws a little shade on the picture along their edges, so that they can be
// read even where the picture is as light as the sheet.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // Which part of the picture lies behind the shapes.
    vec2 size;
    vec2 from;
    // One unit of the stage.
    vec2 step;
};

layout(binding = 1) uniform sampler2D seen;
layout(binding = 2) uniform sampler2D cut;

void main() {
    float open = texture(cut, qt_TexCoord0).a;
    vec3 colour = texture(seen, from + qt_TexCoord0 * size).rgb;

    // How much of what lies towards the light, up and to the left, is sheet.
    float shade = 0.0;
    if (open > 0.0) {
        for (int i = 1; i <= 4; ++i) {
            float d = float(i) * 3.5;
            shade += 3.0 - texture(cut, qt_TexCoord0 + step * vec2(-0.45, -1.0) * d).a
                     - texture(cut, qt_TexCoord0 + step * vec2(-1.0, -0.35) * d).a
                     - texture(cut, qt_TexCoord0 + step * vec2(0.4, -0.9) * d).a;
        }
        shade /= 12.0;
    }
    float light = dot(colour, vec3(0.299, 0.587, 0.114));
    // Only a light grey or white can be taken for the sheet: colours are left alone.
    float high = max(max(colour.r, colour.g), colour.b);
    float grey = 1.0 - smoothstep(0.12, 0.32, (high - min(min(colour.r, colour.g), colour.b)) / max(high, 0.01));
    colour *= (1.0 - 0.42 * shade) * (1.0 - 0.2 * grey * smoothstep(0.7, 0.95, light));

    fragColor = vec4(colour, 1.0) * open * qt_Opacity;
}
