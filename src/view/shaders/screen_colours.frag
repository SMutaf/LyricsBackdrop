#version 440

// The colours of a cover and nothing of its drawing, over the whole of the screen, and
// going over into a page of one colour where words have to be read on it.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 page;
    // How much of the page there is at its end, and from where on it is all there.
    float most;
    float by;
    vec2 pixels;
};

layout(binding = 1) uniform sampler2D source;

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

void main() {
    vec3 c = texture(source, qt_TexCoord0).rgb;
    c = clamp(mix(vec3(dot(c, vec3(0.299, 0.587, 0.114))), c, 1.35), 0.0, 1.0);
    c = mix(c, page.rgb, most * clamp(qt_TexCoord0.x / by, 0.0, 1.0));
    // So slow a change of colour would show its steps.
    vec2 at = floor(qt_TexCoord0 * pixels);
    c += (hash(at) + hash(at + 71.0) - 1.0) / 255.0;
    fragColor = vec4(c, 1.0) * qt_Opacity;
}
