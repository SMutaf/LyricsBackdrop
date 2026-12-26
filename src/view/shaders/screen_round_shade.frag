#version 440

// The shadow that a word in front of the statue throws on her, and on nothing else. See
// screen_round.vert.

layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec2 v_at;
layout(location = 2) in vec2 v_far;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 eye;
    vec4 stand;
    vec4 bent;
    vec4 hung;
    vec2 shown;
    vec2 hers;
    float high;
    float shade;
    float front;
    vec3 ink;
    vec3 over;
    vec3 ground;
};

layout(binding = 1) uniform sampler2D source;
layout(binding = 2) uniform sampler2D her;

void main() {
    vec2 on = vec2((v_at.x - hers.x) / hers.y, v_at.y / high);
    if (v_far.x < 0.0 || on.x < 0.0 || on.x > 1.0) {
        discard;
    }

    float there = min(1.0, 1.25 * textureLod(her, on, 0.0).a);
    if (there < 0.004) {
        discard;
    }

    // The height of the sheet is what its softness goes by, whatever the size of its picture.
    vec2 size = vec2(textureSize(source, 0));
    float mist = log2(max(1.0, size.y * 0.115));
    float dark = 0.0;
    for (int i = 0; i < 4; ++i) {
        vec2 to = (vec2(float(i % 2), float(i / 2)) * 0.076 - vec2(0.038, 0.052)) * size.y / size;
        dark += textureLod(source, v_uv + to, mist).a / 4.0;
    }
    // Nothing of it at the rim of the sheet.
    vec2 rim = min(v_uv, 1.0 - v_uv) * size / size.y;
    dark *= smoothstep(0.0, 0.14, min(rim.x, rim.y));
    fragColor = vec4(0.0, 0.0, 0.0, min(1.0, dark * 1.9) * shade * there) * qt_Opacity;
}
