#version 440

// What three mirrors standing in a triangle make of the pattern between them: each
// turns it over and hands it on to the others, and it goes on without an end. Seen
// down a tube, dark round the rim and sharp only in the middle.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // The room there is, as so many of its heights.
    float wide;
    // How long a mirror is beside the height, and how the three of them stand.
    float side;
    float frame;
    // How soft the picture has to be taken for one pixel of it to be one here.
    float soft;
    // Where the words are, up from the middle, and how far they reach.
    float words;
    float reach;
    // Something else with every frame, for the grain.
    float stir;
    vec2 pixels;
};

layout(binding = 1) uniform sampler2D pattern;

const float kHigh = 0.8660254;
const vec2 kMiddle = vec2(0.5, 0.2886751);

// Where between the mirrors a place out there is seen, as how near it is to each of the
// three corners. The images of the triangle cover the plane, and every corner of an
// image is one of the three over again, the same way round everywhere: so it is enough
// to know which image the place is in and which of the three its first corner is.
vec3 folded(vec2 p) {
    float v = p.y / kHigh;
    vec2 at = vec2(p.x - 0.5 * v, v), cell = floor(at), f = at - cell;
    vec3 w = f.x + f.y < 1.0 ? vec3(1.0 - f.x - f.y, f.x, f.y) : vec3(f.x + f.y - 1.0, 1.0 - f.y, 1.0 - f.x);
    float first = mod(cell.x + 2.0 * cell.y, 3.0);
    return first < 0.5 ? w : first < 1.5 ? w.zxy : w.yzx;
}

// How many mirrors its light has met on the way here.
float met(vec2 p) {
    float v = p.y / kHigh, u = p.x - 0.5 * v;
    return abs(floor(u)) + abs(floor(v)) + abs(floor(1.0 - u - v));
}

vec3 seen(vec3 near, float lod) {
    vec2 p = vec2(near.y + 0.5 * near.z, kHigh * near.z);
    vec3 c = textureLod(pattern, (p + 0.06) / (vec2(1.0, kHigh) + 0.12), lod).rgb;
    return c * c * 2.0;
}

float grain(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

void main() {
    vec2 s = (qt_TexCoord0 - 0.5) * vec2(wide, -1.0);
    float r = length(s / vec2(max(1.0, wide * 0.86), 1.0));
    float c = cos(frame), z = sin(frame);
    vec2 at = mat2(c, z, -z, c) * s / side;

    // Behind the words it is darker and out of focus, as it is towards the rim.
    float up = (s.y - words) / reach;
    float band = exp(-up * up) * smoothstep(1.0, 0.2, abs(s.x) / (0.5 * wide));
    float lod = soft + 4.6 * smoothstep(0.30, 0.66, r) + 2.6 * band;

    // The three colours part a little on the way to the rim.
    float split = 0.006 * smoothstep(0.10, 0.60, r);
    vec3 p = folded(at + kMiddle);
    vec3 colour = seen(p, lod);
    if (split > 0.0) {
        colour.r = seen(folded(at * (1.0 - split) + kMiddle), lod).r;
        colour.b = seen(folded(at * (1.0 + split) + kMiddle), lod).b;
    }

    // Every mirror takes a little of the light, and where two meet there is a seam.
    colour *= pow(vec3(0.945, 0.957, 0.952), vec3(met(at + kMiddle)));
    colour *= mix(0.80, 1.0, smoothstep(0.0, 0.0115, min(p.x, min(p.y, p.z))));

    colour *= smoothstep(0.70, 0.30, r) * (1.0 - 0.62 * band);
    // The brighter it is there the more it gives way, or white words would be lost on it.
    colour /= 1.0 + 3.0 * band * dot(colour, vec3(0.3, 0.6, 0.1));
    colour = pow(colour * (1.0 + 0.18 * colour) / (1.0 + 0.42 * colour), vec3(1.0 / 2.2));
    colour += (grain(floor(qt_TexCoord0 * pixels) + stir * 61.0) - 0.5) * 0.018;
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
