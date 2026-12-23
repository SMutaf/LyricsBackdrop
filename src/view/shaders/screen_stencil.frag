#version 440

// What a stencil leaves on a wall, worked out once for each line:
//   red    how much paint there is      green  which points of it are the first to dry on
//   blue   how dark the wall is under it

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 room;
    float seed;
};

// The stencil, in red: its bridges are black, not empty.
layout(binding = 1) uniform sampler2D soft;
layout(binding = 2) uniform sampler2D wide;

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

float cloud(vec2 p) {
    float sum = 0.0, k = 0.5;
    for (int i = 0; i < 5; ++i) {
        sum += k * noise(p);
        p = mat2(1.6, 1.2, -1.2, 1.6) * p + 7.3;
        k *= 0.5;
    }
    return sum;
}

void main() {
    vec2 p = qt_TexCoord0 * room;
    float near = texture(soft, qt_TexCoord0).r, far = texture(wide, qt_TexCoord0).r;

    float fine = hash(floor(p / 2.0) + seed);
    float body = smoothstep(0.36, 0.60, near + (noise(p / 3.0 + seed) - 0.5) * 0.22) * (0.93 + 0.07 * cloud(p / 40.0 + seed));
    // What drifted past the sheet: dots, the fewer the farther out, and a haze.
    float dots = step(1.0 - far * 0.30, noise(p / 2.6 + seed * 5.0) * 0.55 + fine * 0.45) * smoothstep(0.01, 0.25, far);
    float wall = 0.028 * cloud(p / 210.0) + 0.03 * smoothstep(0.5, 0.8, cloud(p / 9.0));
    fragColor = vec4(max(body, max(dots * 0.8, far * 0.13)), fine, wall / 0.058, 1.0) * qt_Opacity;
}
