#version 440

// How the light and the dark of a picture are shared out, looked up once for each
// picture: sixteen steps from black to white, and at each of them how much of the
// picture is darker than that. Beside it, where its dark begins and its light ends.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
};

layout(binding = 1) uniform sampler2D source;

const int kSide = 20;

void main() {
    float at = floor(qt_TexCoord0.x * 16.0) / 15.0;
    float below = 0.0, sum = 0.0, squares = 0.0, low = 1.0, high = 0.0;
    for (int y = 0; y < kSide; ++y) {
        for (int x = 0; x < kSide; ++x) {
            vec3 c = texture(source, (vec2(float(x), float(y)) + 0.5) / float(kSide)).rgb;
            float l = dot(c, vec3(0.299, 0.587, 0.114));
            below += clamp((at - l) * 15.0 + 0.5, 0.0, 1.0);
            sum += l;
            squares += l * l;
            low = min(low, l);
            high = max(high, l);
        }
    }
    float all = float(kSide * kSide), mean = sum / all;
    float wide = 1.8 * sqrt(max(0.0, squares / all - mean * mean));
    fragColor = vec4(below / all, max(low, mean - wide), min(high, mean + wide), 1.0);
}
