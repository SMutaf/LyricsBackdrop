#version 440

// The rig's one quad, over the whole item. Each corner carries where it is in
// the item's own pixels, which is all the fragment shader needs to know which
// pixel it is lighting.

layout(location = 0) in vec4 position;
layout(location = 1) in vec2 corner;

layout(location = 0) out vec2 v_at;

// The same block as the fragment shader's, to the byte: the scene graph hands
// both stages one buffer.
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    float beamCount;
    float beamWidth;
    float haze;

    vec2 size;
    float hazeTravelled;
    float flash;

    vec4 wash;
    vec4 spot;
    vec4 spotColour;

    float cap;

    vec4 beamPlace[8];
    vec4 beamLight[8];
};

void main() {
    v_at = corner;
    gl_Position = qt_Matrix * position;
}
