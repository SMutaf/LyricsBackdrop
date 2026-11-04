#version 440

// A quad over the whole of whatever is being drawn into. Three of the ink's
// four passes are a pass over every pixel of a target, and all three use
// this.

layout(location = 0) in vec2 position;

layout(location = 0) out vec2 v_at;

void main() {
    // The quad arrives as the corners of the target, from nought to one.
    v_at = position;

    gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
}
