#version 440

// A clock's dial: sixty marks, every fifth one stronger.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 face;
    vec4 ink;
    vec4 faint;
    float radius;
    float grain;
};

const float kTau = 6.28318530718;

void main() {
    vec2 at = (qt_TexCoord0 - 0.5) * (radius * 2.0 + 8.0);
    float far = length(at);
    float turn = atan(at.x, -at.y) / kTau * 60.0;
    turn = turn < 0.0 ? turn + 60.0 : turn;

    float n = mod(floor(turn + 0.5), 60.0);
    float angle = n / 60.0 * kTau;
    vec2 way = vec2(sin(angle), -cos(angle));
    float along = dot(at, way);
    float beside = abs(at.x * way.y - at.y * way.x);

    bool five = mod(n, 5.0) < 0.5;
    float reach = five ? 48.0 : 25.0;
    float edge = max(beside - (five ? 4.5 : 2.0), max(along - (radius - 26.0), radius - 26.0 - reach - along));
    float mark = clamp(0.5 - edge / grain, 0.0, 1.0);

    vec3 colour = mix(face.rgb, five ? ink.rgb : faint.rgb, mark);
    float inside = clamp(0.5 - (far - radius) / grain, 0.0, 1.0);
    fragColor = vec4(colour, 1.0) * inside * qt_Opacity;
}
