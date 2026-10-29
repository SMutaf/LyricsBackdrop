#version 440

// The light lying across a record.
//
// Without a shader this is a linear gradient with a handful of stops clipped
// to a circle, which gives bands with visible edges where the stops are.
// Here the two reflections are a smooth function of the angle round the
// disc, which is what a long light source over a turntable actually leaves:
// two soft bands opposite each other, brightest in the middle and gone at
// their ends.
//
// It does not turn with the record. That is the whole point of it: a
// highlight that turned would read as a picture being spun.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // How bright the reflections are, and which way the light lies.
    float strength;
    float angle;
};

void main() {
    // From the middle of the disc, where the edge is at one.
    vec2 from = qt_TexCoord0 * 2.0 - 1.0;
    float radius = length(from);

    if (radius > 1.0) {
        fragColor = vec4(0.0);
        return;
    }

    // Two bands opposite each other: the light is a line over the disc, so
    // what it leaves is the same on both sides of the middle.
    float turn = atan(from.y, from.x) - angle;
    float band = abs(cos(turn));

    // Narrow enough to read as a reflection rather than a wash, and shaped
    // so there is no edge anywhere in it.
    float light = pow(band, 7.0);

    // Fading out at the rim and at the label, so neither has a line round
    // it: a reflection lies on the vinyl, not on the paper.
    float onTheVinyl = smoothstep(0.0, 0.42, radius) * (1.0 - smoothstep(0.86, 1.0, radius));

    float alpha = light * onTheVinyl * strength * qt_Opacity;

    fragColor = vec4(vec3(alpha), alpha);
}
