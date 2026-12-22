#version 440

// The light a bright card throws on the wallpaper round it: the colours at
// its nearest edge, falling away. Drawn on a square larger than the card.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // This item's size, the card's in the middle of it and its corners, in
    // pixels; how far the light reaches, and how strong it is.
    vec2 size;
    vec2 card;
    float radius;
    float reach;
    float strength;
    // How light the wallpaper is: on a light one the glow colours it, on a
    // dark one it lights it.
    float bright;
};

// The card's colours, as a very small picture.
layout(binding = 1) uniform sampler2D picture;

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

void main() {
    vec2 p = (qt_TexCoord0 - 0.5) * size;
    vec2 q = abs(p) - card * 0.5 + vec2(radius);
    float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;

    vec2 near = clamp(p, -card * 0.44, card * 0.44) / card + 0.5;
    vec3 c = vec3(0.0);
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            c += texture(picture, clamp(near + vec2(float(x), float(y)) * 0.09, vec2(0.02), vec2(0.98))).rgb;
        }
    }
    c /= 9.0;

    // Down to nothing by the item's own edge, so that it has none.
    vec2 room = (size * 0.5 - abs(p)) / (0.5 * (size - card));
    float end = smoothstep(0.0, 0.5, min(room.x, room.y));
    float a = strength * exp(-pow(max(d, 0.0) / reach, 1.1)) * end;
    a = clamp(a + (hash(gl_FragCoord.xy) - 0.5) / 255.0 * step(0.004, a), 0.0, 1.0);
    fragColor = vec4(c * a, a * mix(0.55, 1.0, bright)) * qt_Opacity;
}
