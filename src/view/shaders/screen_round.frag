#version 440

// A word on the oval round the statue, paler the further back it is, and in the colour that
// can be read on her where she is behind it. See screen_round.vert.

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
    if (v_far.x < 0.0) {
        discard;
    }

    // As a word turns away it is pressed together across but not up and down: as sharp as it
    // can be up and down, and so many places across that nothing is missed.
    vec2 size = vec2(textureSize(source, 0));
    vec2 across = dFdx(v_uv), down = dFdy(v_uv);
    float tall = max(1.0, max(abs(across.y), abs(down.y)) * size.y);
    float wide = abs(across.x) + abs(down.x);
    int many = int(clamp(ceil(wide * size.x / tall - 0.4), 1.0, 6.0));
    float word = 0.0;
    for (int i = 0; i < many; ++i) {
        word += textureLod(source, v_uv + vec2(wide * ((float(i) + 0.5) / float(many) - 0.5), 0.0), log2(tall)).a;
    }
    word /= float(many);
    if (word < 0.002) {
        discard;
    }

    vec3 own = mix(ink, ground, v_far.y * 0.8);
    vec2 on = vec2((v_at.x - hers.x) / hers.y, v_at.y / high);
    if (front > 0.5 && on.x > 0.0 && on.x < 1.0) {
        own = mix(own, over, smoothstep(0.28, 0.52, textureLod(her, on, 0.0).a));
    }
    fragColor = vec4(own * word, word) * qt_Opacity;
}
