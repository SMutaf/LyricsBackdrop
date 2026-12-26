#version 440

// Deep water at night, lit by four lamps that nobody sees: only the light each of them
// leaves around itself.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // How large it is in pixels of the display, and as lengths of half its height.
    vec2 pixels;
    vec2 room;
    // Where each lamp is, how far it reaches and how strong it is, and its colour as
    // light adds up.
    vec4 lampOne;
    vec4 lampTwo;
    vec4 lampThree;
    vec4 lampFour;
    vec3 lightOne;
    vec3 lightTwo;
    vec3 lightThree;
    vec3 lightFour;
    vec3 dark;
};

vec3 from(vec2 at, vec4 lamp, vec3 light) {
    vec2 off = (at - lamp.xy) / lamp.z;
    float far = dot(off, off);
    return light * lamp.w * (0.75 * exp(-far * 1.6) + 0.25 / (1.0 + 5.0 * far));
}

void main() {
    vec2 at = qt_TexCoord0 * room;
    vec3 light = dark + 0.62 * (from(at, lampOne, lightOne) + from(at, lampTwo, lightTwo)
                                + from(at, lampThree, lightThree) + from(at, lampFour, lightFour));
    vec3 seen = pow(light, vec3(1.0 / 2.2));
    // A grain finer than a step between two colours, so that none is seen.
    vec2 dot_ = floor(qt_TexCoord0 * pixels);
    seen += (fract(52.9829189 * fract(dot(dot_, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0;
    fragColor = vec4(seen, 1.0) * qt_Opacity;
}
