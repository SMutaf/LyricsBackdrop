#version 440

// A particle's point, added to whatever else landed on the same pixel.

layout(location = 0) in vec4 v_colour;
layout(location = 0) out vec4 fragColor;

void main() {
    fragColor = v_colour;
}
