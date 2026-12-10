#version 440

// One point of light for every texel of a Shadertoy Buffer A, for a shader
// that keeps particles there rather than a picture: each texel is one
// particle, where it is in .xy -- a share of the screen across and up, as a
// Shadertoy uv is -- and how it is moving in .zw.
//
// Nothing comes in but which point this is; the rest is read back out of
// the buffer, so a million particles cost no more memory here than the
// buffer they live in.

layout(location = 0) out vec4 v_colour;

layout(binding = 1) uniform sampler2D particles;

layout(std140, binding = 0) uniform buf {
    // How many particles across the buffer, and how many down.
    vec2 grid;

    // Whether up on the screen is down in the picture drawn into, which it
    // is wherever a device counts its rows from the top.
    float flipY;
    float unused;
};

void main() {
    int across = int(grid.x);
    ivec2 at = ivec2(gl_VertexIndex % across, gl_VertexIndex / across);
    vec4 particle = texelFetch(particles, at, 0);

    vec2 place = particle.xy * 2.0 - 1.0;
    if (flipY > 0.5) {
        place.y = -place.y;
    }

    // What is added up where it lands: one for being there, and how fast
    // it is going, so the picture can colour a place by the speed of what
    // passes through it.
    v_colour = vec4(1.0, length(particle.zw), 0.0, 0.0);

    gl_Position = vec4(place, 0.0, 1.0);
    gl_PointSize = 1.0;
}
