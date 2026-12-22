#version 440

// A record under a lamp: its grooves, the gaps between the songs on it, and
// two fans of light lying across them, which stay where they are while it
// turns. The label is drawn over it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    // How far out the label reaches, as a share of the record.
    float inner;
    vec4 tone;
};

void main() {
    vec2 p = (qt_TexCoord0 - 0.5) * size;
    float whole = size.x * 0.5;
    float r = length(p);
    float q = r / whole;
    float a = atan(p.y, p.x);
    // Grooves finer than the screen would turn to rings that are not there.
    float groove = mix(0.5, 0.5 + 0.5 * sin(r * 2.05), smoothstep(120.0, 220.0, whole));
    float band = 0.7 + 0.3 * sin(q * 61.0) * sin(q * 23.0);
    float fan = pow(abs(cos(a + 2.05)), 18.0) + 0.5 * pow(abs(cos(a + 0.6)), 30.0);
    float v = 9.0 + 7.0 * groove * band;
    float t = fan * (26.0 + 38.0 * groove * band);
    if (q > 0.965) { v = 16.0; t = fan * 60.0; }
    if (q < inner + 0.045) { v = 10.0; t = fan * 26.0; }
    float thin = max(0.0045, 0.6 / whole);
    if (abs(q - 0.86) < thin || abs(q - 0.70) < thin || abs(q - 0.55) < thin) { v = 6.0; t = fan * 80.0; }
    if (q > 0.985) { t += 30.0 * max(0.0, (-p.x - p.y) / max(r, 1.0)); }
    vec3 c = (vec3(v) + t * tone.rgb * 1.27) / 255.0;
    float on = clamp((whole - r) * 0.9, 0.0, 1.0);
    fragColor = vec4(c * on, on) * qt_Opacity;
}
