#version 440

// A line strung through particles, and the light round it. In .r how much of
// it is on a pixel, in .g that much of what it is to be coloured by, and in .b
// how much of its light: of these the most any line has there is kept, so that
// one that turns back on itself, or lies along another, has no brighter knots
// in it. In .a the light again, but added up, which is how thick they lie.

layout(location = 0) in vec4 v_dot;
layout(location = 1) in vec2 v_strength;
layout(location = 0) out vec4 fragColor;

void main() {
    // One narrower than a pixel is drawn a pixel wide and fainter instead.
    float wide = max(v_dot.z, 0.55);
    float thin = clamp(v_dot.z / wide, 0.0, 1.0);
    float off = abs(v_dot.y);
    float here = clamp(wide + 0.5 - off, 0.0, 1.0) * thin * v_strength.x;
    float far = off / wide;
    float light = max(exp(-far * far * 0.62) - 0.0038, 0.0) * thin * v_strength.x;
    fragColor = vec4(here, here * v_strength.y, light, light);
}
