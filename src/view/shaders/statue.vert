#version 440

// A corner of the statue or of one of her leaves, which has been worked out already: where
// it is in pixels, and how near.

layout(location = 0) in vec3 place;
layout(location = 1) in vec2 light;
layout(location = 2) in vec2 across;

layout(location = 0) out vec2 v_light;
layout(location = 1) out vec2 v_across;

layout(std140, binding = 0) uniform buf {
    // What the clip space of this device is to that of OpenGL, and the size of what is
    // drawn on.
    mat4 clip;
    vec2 room;
};

void main() {
    v_light = light;
    v_across = across;
    gl_Position = clip * vec4(place.xy / room * vec2(2.0, -2.0) + vec2(-1.0, 1.0), -place.z, 1.0);
}
