#version 440

layout(location = 0) in vec4 v_colour;
layout(location = 1) in vec2 v_inside;
layout(location = 2) in vec4 v_shape;
layout(location = 3) in float v_fade;

layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float glow;
    float glowMargin;
    float fadeAtTheFloor;
};

// How far outside a piece a point is, in pixels, negative inside it.
//
// Only the top corners are rounded unless the corner asked for is negative,
// because a bar stands on the floor of the row and a floor is not somewhere
// a corner is seen.
float outsideThePiece(vec2 at, float halfWide, float bottom, float top, float corner) {
    float middle = (bottom + top) * 0.5;
    vec2 halves = vec2(halfWide, max((top - bottom) * 0.5, 0.001));

    vec2 away = vec2(at.x, at.y - middle);

    float most = min(halves.x, halves.y);
    float rounding = (corner < 0.0) ? min(-corner, most)
                                    : ((away.y > 0.0) ? min(corner, most) : 0.0);

    vec2 q = abs(away) - halves + rounding;

    return min(max(q.x, q.y), 0.0) + length(max(q, vec2(0.0))) - rounding;
}

void main() {
    float halfWide = v_shape.x;
    float bottom = v_shape.y;
    float top = v_shape.z;
    float corner = v_shape.w;

    bool reflected = v_fade < 0.0;
    float standing = max(abs(v_fade), 0.001);

    float beyond = outsideThePiece(v_inside, halfWide, bottom, top, corner);

    // The piece itself, with a pixel of softness at its edge rather than a
    // staircase.
    float core = 1.0 - smoothstep(-0.5, 0.5, beyond);

    // Full colour at the top of the bar and thinner towards the floor, which
    // is what gives a bar its weight. A reflection is the other way round:
    // brightest where it meets the row and gone a little further down.
    float up = clamp(v_inside.y / standing, 0.0, 1.0);
    float fading = reflected ? (1.0 - up) : fadeAtTheFloor + (1.0 - fadeAtTheFloor) * up;

    // The light around it, falling off over the room the quad was given for
    // it. A reflection does not glow: it is the reflection of one.
    float halo = 0.0;
    if (!reflected && glow > 0.0 && glowMargin > 0.0) {
        float away = max(beyond, 0.0) / glowMargin;
        halo = glow * 0.5 * exp(-3.0 * away * away);
    }

    float alpha = clamp(core * fading + halo, 0.0, 1.0) * v_colour.a * qt_Opacity;

    // Premultiplied, which is what the scene graph blends with: an edge at no
    // opacity is an edge at no colour.
    fragColor = vec4(v_colour.rgb * alpha, alpha);
}
