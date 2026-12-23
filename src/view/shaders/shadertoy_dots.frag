#version 440

// A dot, added to whatever else landed on the same pixels: in .r how much of
// it is here and in .g that much of what it is to be coloured by; and in .a
// and .b the same of the light round it, which reaches three times as far.

layout(location = 0) in vec4 v_dot;
layout(location = 1) in vec2 v_strength;
layout(location = 0) out vec4 fragColor;

void main() {
    // One narrower than a pixel is drawn a pixel wide and fainter instead, so
    // a far row neither breaks up nor crawls as it moves.
    float wide = max(v_dot.z, 0.55);
    float thin = clamp(v_dot.z / wide, 0.0, 1.0);
    float here = clamp(wide + 0.5 - length(v_dot.xy), 0.0, 1.0) * thin * thin * v_strength.x;
    float far = length(v_dot.xy) / wide;
    float light = max(exp(-far * far * 0.62) - 0.0038, 0.0) * thin * thin * v_strength.x;
    fragColor = vec4(here, here * v_strength.y, light * v_strength.y, light);
}
