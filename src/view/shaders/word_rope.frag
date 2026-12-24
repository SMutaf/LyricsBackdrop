#version 440

// A clothesline: hanging a little, stirred by the wind, and dipping where
// something has just been pegged on; with its shade under it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // How far on the wind is, and how wide a pixel of the screen is here.
    float wind;
    float soft;

    vec2 size;
    vec4 colour;

    // Up to eight dips: where along the rope each is, and how deep.
    vec4 at1;
    vec4 at2;
    vec4 dip1;
    vec4 dip2;
};

float dips(vec4 at, vec4 dip, float x) {
    vec4 off = (x - at) / 130.0;
    return dot(dip, exp(-off * off));
}

// The same as rope() of the style, which hangs the cloths by it.
float height(float x) {
    float half_ = size.x / 2.0;
    float off = (x - half_) / (half_ + 30.0);
    return 48.0 * (1.0 - off * off) + 2.0 * sin(wind + x * 0.006) + dips(at1, dip1, x) + dips(at2, dip2, x);
}

float line(vec2 at, float wide) {
    float here = height(at.x);
    float slope = (height(at.x + 1.0) - here);
    float away = abs(at.y - here) / sqrt(1.0 + slope * slope);
    return clamp((wide / 2.0 - away) / soft + 0.5, 0.0, 1.0);
}

void main() {
    // The rope starts thirty units under the top of this, for a dip that
    // swings back over it.
    vec2 at = qt_TexCoord0 * size - vec2(0.0, 30.0);
    float rope = line(at, 2.6);
    float shade = 0.28 * line(at - vec2(0.0, 4.0), 3.0) * (1.0 - rope);
    fragColor = vec4(colour.rgb * rope, rope + shade) * qt_Opacity;
}
