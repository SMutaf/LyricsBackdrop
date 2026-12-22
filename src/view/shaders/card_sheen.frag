#version 440

// Light or shade laid over something at an angle, or round a point: four
// colours, each at its place along the way, running into one another. The
// scene's own gradients go only across or down.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    // Which way it runs, in turns' radians from straight up, clockwise.
    float angle;
    // Nought along that way; one, outwards from the middle, as far as reach.
    float round_;
    vec2 middle;
    vec2 reach;
    vec4 stops;
    vec4 c0;
    vec4 c1;
    vec4 c2;
    vec4 c3;
};

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

void main() {
    float t;
    if (round_ > 0.5) {
        t = length((qt_TexCoord0 - middle) / reach);
    } else {
        vec2 way = vec2(sin(angle), -cos(angle));
        float long_ = abs(size.x * way.x) + abs(size.y * way.y);
        t = dot((qt_TexCoord0 - 0.5) * size, way) / long_ + 0.5;
    }
    vec4 c = mix(c0, c1, clamp((t - stops.x) / max(stops.y - stops.x, 1e-5), 0.0, 1.0));
    c = mix(c, c2, clamp((t - stops.y) / max(stops.z - stops.y, 1e-5), 0.0, 1.0));
    c = mix(c, c3, clamp((t - stops.z) / max(stops.w - stops.z, 1e-5), 0.0, 1.0));
    c += (hash(gl_FragCoord.xy) - 0.5) / 255.0 * step(0.003, c.a);
    fragColor = clamp(c, 0.0, 1.0) * qt_Opacity;
}
