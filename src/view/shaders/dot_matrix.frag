#version 440

// A board of round lamps on a square grid, lit where what is drawn under it
// is drawn.
//
// Each lamp looks at what is under its own middle and a little round it, and
// is lit as brightly and in the colour of what it finds there; where it finds
// nothing it stays a dim, unlit lamp. Lit lamps throw a little light past
// their rim. A rectangle may be left out, for something else drawing its own
// lamps on the same grid there.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // The item's size and the distance from one lamp to the next, in pixels.
    vec2 size;
    float pitch;

    // An unlit lamp, premultiplied.
    vec4 off;

    // Left out: x, y, width and height in pixels; no width, nothing.
    vec4 hole;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    vec2 at = qt_TexCoord0 * size;

    if (hole.z > 0.0 && at.x >= hole.x && at.y >= hole.y
        && at.x < hole.x + hole.z && at.y < hole.y + hole.w) {
        fragColor = vec4(0.0);
        return;
    }

    vec2 cell = floor(at / pitch);
    vec2 middle = (cell + 0.5) * pitch;

    // What is under the lamp: its middle and four points round it, so a thin
    // stroke passing between two lamps still lights one.
    vec2 texel = 1.0 / size;
    float r = pitch * 0.18;
    vec4 found = texture(source, middle * texel);
    vec4 a = texture(source, (middle + vec2(r, 0.0)) * texel);
    vec4 b = texture(source, (middle - vec2(r, 0.0)) * texel);
    vec4 c = texture(source, (middle + vec2(0.0, r)) * texel);
    vec4 d = texture(source, (middle - vec2(0.0, r)) * texel);
    vec4 best = found;
    if (a.a > best.a) best = a;
    if (b.a > best.a) best = b;
    if (c.a > best.a) best = c;
    if (d.a > best.a) best = d;

    float lit = smoothstep(0.22, 0.6, best.a);
    vec3 colour = best.a > 0.001 ? best.rgb / best.a : vec3(0.0);

    // The lamp's disc, its edge a pixel soft, and the light past its rim.
    float radius = pitch * 0.4;
    float away = length(at - middle);
    float disc = 1.0 - smoothstep(radius - 1.0, radius, away);
    float halo = exp(-max(0.0, away - radius) / (pitch * 0.18)) * 0.35;

    vec4 lamp = mix(off, vec4(colour * 1.08, 1.0), lit) * disc;
    lamp += vec4(colour, 1.0) * lit * halo * (1.0 - disc);

    fragColor = lamp * qt_Opacity;
}
