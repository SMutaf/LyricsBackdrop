#version 440

// The smoke in its one colour, over one colour: its own depth in the shade, more of its
// light where the light falls. It was worked out in fewer pixels than the display has and
// is drawn out smoothly.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 pixels;
    // In how many the smoke was worked out.
    vec2 few;
    vec3 ground;
    vec3 smoke;
};

layout(binding = 1) uniform sampler2D worked;

vec4 between(vec2 u) {
    u = u * few - 0.5;
    vec2 f = fract(u);
    u -= f;
    vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f)), w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
    vec2 w2 = f * (0.5 + f * (2.0 - 1.5 * f)), w3 = f * f * (-0.5 + 0.5 * f), g = w1 + w2;
    vec2 m = (u + 0.5 + w2 / g) / few, a = (u - 0.5) / few, b = (u + 2.5) / few;
    vec4 sum = textureLod(worked, vec2(m.x, a.y), 0.0) * g.x * w0.y + textureLod(worked, vec2(a.x, m.y), 0.0) * w0.x * g.y
               + textureLod(worked, m, 0.0) * g.x * g.y + textureLod(worked, vec2(b.x, m.y), 0.0) * w3.x * g.y
               + textureLod(worked, vec2(m.x, b.y), 0.0) * g.x * w3.y;
    return clamp(sum / (g.x * w0.y + w0.x * g.y + g.x * g.y + w3.x * g.y + g.x * w3.y), 0.0, 1.0);
}

void main() {
    // Most of the display has none.
    vec4 s = textureLod(worked, qt_TexCoord0, 0.0);
    s = s.g > 0.0 ? between(qt_TexCoord0) : s;
    float a = s.g, l = pow(a > 0.004 ? clamp(s.r / a, 0.0, 1.0) : 0.0, 1.32);
    float top = max(smoke.r, max(smoke.g, smoke.b));
    vec3 hue = smoke / max(top, 1e-3);
    vec3 deep = pow(hue, vec3(1.5)) * top * 0.13 + smoke * 0.02;
    vec3 high = min(vec3(1.0), pow(hue, vec3(0.62)) * mix(top, 1.0, 0.35) * 1.04);
    vec3 c = l < 0.55 ? mix(deep, smoke * 0.90, l / 0.55) : mix(smoke * 0.90, high, (l - 0.55) / 0.45);
    c = pow(max(mix(ground, c, a), 0.0), vec3(1.0 / 2.2));
    vec2 dot_ = floor(qt_TexCoord0 * pixels);
    c += (fract(52.9829189 * fract(dot(dot_, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0;
    fragColor = vec4(c, 1.0) * qt_Opacity;
}
