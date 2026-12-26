#version 440

// Something to make billows of: round lumps in three sizes and a soft drift, in a cube
// that can be laid beside itself in every direction. It is written out slice by slice
// into one picture, once, for screen_smoke.frag to look things up in.
//
// A place in the picture has two of the four, each in its own slice and in the next, so
// that one look is enough for what lies between them.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // Nothing: the large lumps and the drift. One: the middling and the small ones.
    float small;
};

// The cube is 128 a side; a slice has one more all round, and there are 12 to a row.
const float SIDE = 128.0, SLICE = 130.0;
const vec2 SIZE = vec2(1560.0, 1430.0);

vec3 drawn(ivec3 c, int many) {
    c = ((c % many) + many) % many;
    uvec3 v = uvec3(c + many * 7) * uvec3(1664525u, 1013904223u, 374761393u) + 1013904223u;
    v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
    v ^= v >> 16u;
    v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
    return vec3(v & 0xffffu) / 65535.0;
}

float lump(vec3 p, int many) {
    p *= float(many);
    ivec3 c = ivec3(floor(p));
    vec3 f = fract(p);
    float near = 9.0;
    for (int k = -1; k <= 1; ++k) {
        for (int j = -1; j <= 1; ++j) {
            for (int i = -1; i <= 1; ++i) {
                vec3 d = vec3(i, j, k) + 0.12 + 0.76 * drawn(c + ivec3(i, j, k), many) - f;
                near = min(near, dot(d, d));
            }
        }
    }
    return clamp(1.0 - near * 1.15, 0.0, 1.0);
}

float wander(vec3 p, int many) {
    p *= float(many);
    ivec3 c = ivec3(floor(p));
    vec3 f = fract(p), s = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    float sum = 0.0;
    for (int i = 0; i < 8; ++i) {
        ivec3 g = ivec3(i & 1, (i >> 1) & 1, i >> 2);
        vec3 w = mix(1.0 - s, s, vec3(g));
        sum += w.x * w.y * w.z * dot(drawn(c + g, many) * 2.0 - 1.0, f - vec3(g));
    }
    return sum;
}

vec2 both(vec3 p) {
    return small > 0.5 ? vec2(lump(p + 0.31, 9), lump(p + 0.67, 19))
                       : vec2(lump(p, 4), 0.5 + 0.5 * wander(p, 3) + 0.25 * wander(p, 7));
}

void main() {
    vec2 at = floor(qt_TexCoord0 * SIZE), slice = floor(at / SLICE);
    vec2 inside = (at - slice * SLICE - 0.5) / SIDE;
    float z = slice.x + slice.y * 12.0;
    vec2 here = both(vec3(inside, (z + 0.5) / SIDE)), next = both(vec3(inside, (z + 1.5) / SIDE));
    fragColor = vec4(here.x, next.x, here.y, next.y);
}
