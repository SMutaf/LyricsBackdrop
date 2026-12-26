#version 440

// A leaf: how light it is in red, already multiplied by how solid it is, and that in alpha.
// Its edge fades out over one pixel.

layout(location = 0) in vec2 v_light;
layout(location = 1) in vec2 v_across;

layout(location = 0) out vec4 fragColor;

void main() {
    float alpha = v_light.y * clamp(v_across.y + 0.5 - abs(v_across.x), 0.0, 1.0);
    fragColor = vec4(v_light.x * alpha, 0.0, 0.0, alpha);
}
