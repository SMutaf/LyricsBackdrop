#version 440

// The wash that makes a strand a strand.
//
// The ink is kept on a sheet that is never cleared, so every mark laid on
// it stays where it was put and a moving filament leaves a line of them.
// This pass takes a little of it away each frame. How little is what sets
// how long the strands are: wash hard and they are short dashes, wash
// gently and they are long curling threads.
//
// It is a draw rather than a read, because reading the sheet being written
// to is the one thing a graphics card will not do. Blended as ordinary
// transparency over what is there, it carries every pixel the same way
// towards nothing.

layout(location = 0) in vec2 v_at;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    // How much of the sheet goes this frame.
    float wash;
};

void main() {
    fragColor = vec4(0.0, 0.0, 0.0, wash);
}
