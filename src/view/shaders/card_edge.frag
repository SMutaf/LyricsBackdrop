#version 440

// The shade a rounded box casts: inside it, round its edge, as in something
// sunk into the card; or outside it, under something lying on the card.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // This item, and the box in the middle of it, in pixels.
    vec2 size;
    vec2 box;
    float radius;
    // How soft, how far it has fallen, and whether it is outside.
    float blur;
    vec2 drop;
    float outside;
    vec4 tone;
};

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float away(vec2 p) {
    vec2 q = abs(p) - box * 0.5 + vec2(radius);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
}

void main() {
    vec2 p = (qt_TexCoord0 - 0.5) * size;
    float far = smoothstep(-max(blur, 0.7), max(blur, 0.7), away(p - drop));
    float a = outside > 0.5 ? 1.0 - far : far * (1.0 - smoothstep(-0.7, 0.3, away(p)));
    vec4 c = tone * a;
    c += (hash(gl_FragCoord.xy) - 0.5) / 255.0 * step(0.004, c.a);
    fragColor = clamp(c, 0.0, 1.0) * qt_Opacity;
}
