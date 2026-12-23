#version 440

// One round dot for every texel of a Shadertoy Buffer A that has a size, for
// a shader whose particles are things to be seen rather than specks of light:
// where each is in .xy, a share of the screen across and up; in .z its radius
// in sixteenths of a pixel, a whole number, with how strong it is after the
// point; and in .w what the picture is to colour it by.
//
// Two triangles each, because a point drawn as a point is one pixel on
// Direct3D whatever size it asks for. As with the points, nothing comes in but
// which vertex this is.

layout(location = 0) out vec4 v_dot;
layout(location = 1) out vec2 v_strength;

layout(binding = 1) uniform sampler2D particles;

layout(std140, binding = 0) uniform buf {
    // How many particles across the buffer, and how many down.
    vec2 grid;

    // Whether up on the screen is down in the picture drawn into, which it
    // is wherever a device counts its rows from the top.
    float flipY;
    float unused;

    // How big the picture drawn into is, in pixels.
    vec2 size;
    vec2 alsoUnused;
};

void main() {
    int dot = gl_VertexIndex / 6;
    int corner = gl_VertexIndex - dot * 6;
    int across = int(grid.x);
    vec4 particle = texelFetch(particles, ivec2(dot % across, dot / across), 0);

    float radius = floor(particle.z) / 16.0;
    float strength = fract(particle.z);
    if (particle.z <= 0.0 || strength <= 0.0) {
        // Not one to draw: all six corners on one spot, off the screen.
        v_dot = vec4(0.0);
        v_strength = vec2(0.0);
        gl_Position = vec4(-2.0, -2.0, 0.0, 1.0);
        return;
    }

    // Two triangles: 0 1 2, 2 1 3.
    int which = corner == 0 ? 0 : corner == 1 || corner == 4 ? 1 : corner == 5 ? 3 : 2;
    vec2 side = vec2(float(which & 1), float(which >> 1)) * 2.0 - 1.0;

    // Room round it for its edge to fade out in, and for its light.
    vec2 off = side * (max(radius, 0.55) * 3.0 + 1.0);

    vec2 place = particle.xy * 2.0 - 1.0 + off * 2.0 / size;
    if (flipY > 0.5) {
        place.y = -place.y;
    }

    v_dot = vec4(off, radius, 0.0);
    v_strength = vec2(strength, particle.w);
    gl_Position = vec4(place, 0.0, 1.0);
}
