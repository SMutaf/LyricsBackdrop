#version 440

// A ring round a cover: all of it faint, and as far as the song has gone lit,
// from one colour to another, with round ends.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // Across, the ring's thickness, both in pixels; how much of it is lit.
    float side;
    float thick;
    float share;
    float faint;
    vec4 from;
    vec4 to;
};

const float kTurn = 6.2831853;

void main() {
    vec2 p = vec2(qt_TexCoord0.x - 0.5, 0.5 - qt_TexCoord0.y) * side;
    float mid = side * 0.5 - thick * 0.5 - 1.0;
    float round_ = fract(atan(p.x, p.y) / kTurn);
    float ring = abs(length(p) - mid) - thick * 0.5;

    vec2 end = mid * vec2(sin(share * kTurn), cos(share * kTurn));
    float ends = min(length(p - vec2(0.0, mid)), length(p - end)) - thick * 0.5;
    float lit = share <= 0.001 ? 1.0 : round_ <= share ? ring : ends;

    float all = smoothstep(0.6, -0.6, ring) * faint;
    float on = smoothstep(0.6, -0.6, lit);
    vec3 c = mix(from.rgb, to.rgb, clamp(round_ / max(share, 0.001), 0.0, 1.0) * step(round_, share));
    fragColor = (vec4(c, 1.0) * on + vec4(all) * (1.0 - on)) * qt_Opacity;
}
