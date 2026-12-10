#version 440

// One triangle over the whole target, big enough that the part of it on
// the target is all of the target: every pixel is a Shadertoy pixel.

layout(location = 0) in vec2 position;

void main() {
    gl_Position = vec4(position, 0.0, 1.0);
}
