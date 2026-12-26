#version 440

// The room the statue stands in: empty, a little darker towards its corners, with a soft
// shadow where she stands.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // The display and where her foot is on it, in heights of hers.
    vec2 room;
    vec2 foot;
    vec3 ground;
};

float grain(vec2 at) {
    return fract(sin(dot(at, vec2(12.9898, 78.233))) * 43758.5453);
}

void main() {
    vec2 off = qt_TexCoord0 * room - foot;
    vec2 close = off * vec2(3.4, 16.0), wide = off * vec2(1.5, 7.0);
    float shadow = 0.17 * exp(-dot(close, close)) + 0.07 * exp(-dot(wide, wide));

    vec2 middle = (qt_TexCoord0 - vec2(0.5, 0.44)) * vec2(room.x / room.y, 1.0);
    float light = 1.0 - 0.055 * smoothstep(0.35, 1.25, length(middle));

    // A step of a colour is as wide as a hand here: a little noise hides it.
    vec3 colour = ground * (light - shadow) + (grain(gl_FragCoord.xy) - 0.5) / 255.0;
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
