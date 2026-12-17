#version 440

// A soft shadow under a square or a disc.
//
// Without a shader this is five shapes stacked behind each other, each a
// little larger and fainter, which from a step away reads as a shadow but
// has five faint edges in it. Here it is the distance to the shape itself,
// turned into a falloff: one smooth gradient, no edges anywhere, and one
// quad to draw.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // How dark the shadow is where the thing meets it.
    float strength;

    // How far it reaches and how far it falls, as shares of the item.
    float spread;
    float drop;

    // How round the corners of the thing standing in front of it are, as a
    // share of its width. Half of it is a disc.
    float corner;

    // Its colour.
    vec4 tone;
};

// How far outside a rounded square a point is, from its middle.
float outsideTheShape(vec2 from, vec2 halves, float rounding) {
    vec2 q = abs(from) - halves + rounding;
    return min(max(q.x, q.y), 0.0) + length(max(q, vec2(0.0))) - rounding;
}

void main() {
    // The item is the shape plus the room its shadow needs on every side, so
    // the shape itself is the middle of it.
    float room = max(spread, 0.0001);

    vec2 from = qt_TexCoord0 * 2.0 - 1.0;

    // Fallen a little, so the light is above rather than straight on.
    from.y -= drop;

    vec2 halves = vec2(1.0) - vec2(room);
    float rounding = clamp(corner, 0.0, 0.5) * 2.0 * halves.x;

    float beyond = outsideTheShape(from, halves, rounding);

    // Darkest where the shape meets it and gone by the edge of the room it
    // was given, with no edge of its own anywhere in between.
    float away = clamp(beyond / room, 0.0, 1.0);
    float dark = strength * (1.0 - away) * (1.0 - away) * (1.0 - 0.35 * away);

    float alpha = clamp(dark, 0.0, 1.0) * qt_Opacity;

    fragColor = vec4(tone.rgb * alpha, alpha);
}
