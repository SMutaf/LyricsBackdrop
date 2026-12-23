#version 440

// The particles of a Shadertoy Buffer A joined up into lines, for a shader
// that draws with thread rather than with specks: so many of them, one after
// another, are one line that runs back into its own start. Each is kept as a
// dot is -- see shadertoy_dots.vert -- with its radius half the line's width
// there, so that along a line the width,
// the strength and what it is coloured by all run from one to the next.
//
// Two triangles for each stretch between two of them. Its ends are cut along
// the line that halves the corner there, which the next stretch's is as well,
// so nothing is drawn twice where they meet and no bright bead is left there.

layout(location = 0) out vec4 v_dot;
layout(location = 1) out vec2 v_strength;

layout(binding = 1) uniform sampler2D particles;

layout(std140, binding = 0) uniform buf {
    // How many particles across the buffer, and how many down.
    vec2 grid;

    // Whether up on the screen is down in the picture drawn into, which it
    // is wherever a device counts its rows from the top.
    float flipY;

    // How many of them make one line.
    float strand;

    // How big the picture drawn into is, in pixels.
    vec2 size;
    vec2 alsoUnused;
};

vec4 particleAt(int line, int along, int each) {
    int which = line * each + (along + each) % each;
    int across = int(grid.x);
    return texelFetch(particles, ivec2(which % across, which / across), 0);
}

bool drawn(vec4 particle) {
    return particle.z > 0.0 && fract(particle.z) > 0.0;
}

void main() {
    int each = max(int(strand), 2);
    int stretch = gl_VertexIndex / 6;
    int corner = gl_VertexIndex - stretch * 6;
    int line = stretch / each;

    // Two triangles, 0 1 2 and 2 1 3: the first bit is which side of the
    // line, the second which end of the stretch.
    int which = corner == 0 ? 0 : corner == 1 || corner == 4 ? 1 : corner == 5 ? 3 : 2;
    int end = which >> 1;
    float side = float(which & 1) * 2.0 - 1.0;

    int along = stretch - line * each + end;
    vec4 here = particleAt(line, along, each);
    vec4 before = particleAt(line, along - 1, each);
    vec4 after = particleAt(line, along + 1, each);

    if (!drawn(here) || !drawn(end == 0 ? after : before)) {
        v_dot = vec4(0.0);
        v_strength = vec2(0.0);
        gl_Position = vec4(-2.0, -2.0, 0.0, 1.0);
        return;
    }

    vec2 in_ = (here.xy - before.xy) * size;
    vec2 out_ = (after.xy - here.xy) * size;
    in_ = drawn(before) && dot(in_, in_) > 1e-8 ? normalize(in_) : vec2(0.0);
    out_ = drawn(after) && dot(out_, out_) > 1e-8 ? normalize(out_) : vec2(0.0);
    vec2 way = in_ + out_;
    way = dot(way, way) > 1e-4 ? normalize(way) : (dot(out_, out_) > 0.5 ? out_ : vec2(1.0, 0.0));
    vec2 across = vec2(-way.y, way.x);

    // A cut across a corner is longer than the line is wide. Not where it
    // turns back on itself, where that would be a tick across its end.
    float longer = 1.0 / max(dot(way, dot(out_, out_) > 0.5 ? out_ : way), 0.5);
    longer = mix(1.0, longer, smoothstep(0.0, 0.5, dot(in_, out_)));

    float radius = floor(here.z) / 16.0;
    float reach = max(radius, 0.55) * 3.0 + 1.0;

    vec2 place = here.xy * 2.0 - 1.0 + across * side * reach * longer * 2.0 / size;
    if (flipY > 0.5) {
        place.y = -place.y;
    }

    v_dot = vec4(0.0, side * reach, radius, 0.0);
    v_strength = vec2(fract(here.z), here.w);
    gl_Position = vec4(place, 0.0, 1.0);
}
