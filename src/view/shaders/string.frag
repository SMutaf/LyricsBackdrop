#version 440

layout(location = 0) in vec4 v_colour;
layout(location = 1) in vec3 v_across;

layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float glowWidth;
};

void main() {
    float away = abs(v_across.x);
    float halfThick = max(v_across.y, 0.25);
    float lit = v_across.z;

    // The string itself: solid to within half a pixel of its edge and faded
    // over that last half pixel, which is the honest way to draw a line a
    // pixel and a half wide.
    float core = 1.0 - smoothstep(halfThick - 0.5, halfThick + 0.5, away);

    // The light around it. It is the string's own colour, so a blue string
    // is lit blue, and it falls off smoothly rather than ending at the edge
    // of a second ribbon.
    float halo = 0.0;
    if (lit > 0.0 && glowWidth > 0.0) {
        float beyond = max(away - halfThick, 0.0) / glowWidth;
        halo = lit * 0.55 * exp(-3.2 * beyond * beyond);
    }

    float alpha = clamp(core + halo, 0.0, 1.0) * v_colour.a * qt_Opacity;

    fragColor = vec4(v_colour.rgb * alpha, alpha);
}
