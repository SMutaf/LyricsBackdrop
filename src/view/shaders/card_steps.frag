#version 440

// The music in short steps of light, one column beside another, each lit as
// high as its level: cyan at the foot and magenta at the top, with a little
// light of their own round them. How high each column stands is read from a
// picture one pixel tall with a pixel to a column.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    // Columns across and steps up; how much of its place a step fills.
    vec2 many;
    vec2 fills;
    vec4 low;
    vec4 high;
};

layout(binding = 1) uniform sampler2D levels;

float lit(vec2 cell) {
    if (cell.x < 0.0 || cell.x >= many.x || cell.y < 0.0) return 0.0;
    float level = texture(levels, vec2((cell.x + 0.5) / many.x, 0.5)).r;
    float steps = max(1.0, floor(level * many.y + 0.5));
    return cell.y < steps ? 1.0 : 0.0;
}

void main() {
    // A step of room all round, for the light of the outermost.
    vec2 place = size / (many + 2.0);
    vec2 p = vec2(qt_TexCoord0.x * size.x, (1.0 - qt_TexCoord0.y) * size.y);
    p -= place;
    vec2 cell = floor(p / place);
    vec2 half_ = place * fills * 0.5;

    vec2 q = abs(p - (cell + 0.5) * place) - half_;
    float body = (1.0 - smoothstep(-0.5, 0.5, max(q.x, q.y))) * lit(cell);

    float thrown = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            vec2 there = cell + vec2(float(x), float(y));
            vec2 e = max(abs(p - (there + 0.5) * place) - half_, 0.0);
            thrown = max(thrown, lit(there) * exp(-length(e) / (place.y * 0.55)));
        }
    }

    float t = clamp(p.y / (place.y * many.y), 0.0, 1.0);
    const vec3 violet = vec3(0.54, 0.42, 1.0);
    vec3 c = t < 0.55 ? mix(low.rgb, violet, t / 0.55) : mix(violet, high.rgb, (t - 0.55) / 0.45);
    float a = max(body, thrown * 0.2);
    fragColor = vec4(c * a, a) * qt_Opacity;
}
