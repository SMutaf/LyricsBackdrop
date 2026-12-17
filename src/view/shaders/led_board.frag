#version 440

// The spectrum device's board: round lamps on a grid, lit where the bars
// drawn under it are. Each lamp takes the colour of what is under its
// middle; a lit lamp throws a soft halo past its rim onto the black glass,
// and an unlit one stays a faint dark dot. On the beat they all burn a
// little brighter.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    vec2 size;      // the board, pixels
    vec2 grid;      // columns, rows
    float lamp;     // a lamp's radius as a share of its cell
    float boost;    // extra brightness on the beat, 0..1
    vec4 off;       // an unlit lamp
};

layout(binding = 1) uniform sampler2D source;

vec4 lampAt(vec2 cell) {
    vec2 uv = (cell + 0.5) / grid;
    return texture(source, uv);
}

void main() {
    vec2 p = qt_TexCoord0 * grid;
    vec2 cell = floor(p);
    vec2 f = fract(p) - 0.5;
    float aspect = (size.x / grid.x) / (size.y / grid.y);
    f.x *= aspect;
    float d = length(f);

    vec4 here = lampAt(cell);
    float rim = 0.5 * lamp;
    float body = 1.0 - smoothstep(rim - 0.06, rim + 0.02, d);

    // The lamp, lit or not, with a brighter middle like a real LED.
    vec3 lit = here.a > 0.001 ? here.rgb / here.a : vec3(0.0);
    float on = here.a;
    float core = 1.0 + 0.6 * (1.0 - smoothstep(0.0, rim, d));
    vec3 colour = mix(off.rgb, lit * core * (1.0 + 0.35 * boost), on) * body;
    float alpha = max(body * off.a, body * on);

    // Halo from this lamp and its neighbours.
    vec3 halo = vec3(0.0);
    for (int j = -1; j <= 1; ++j) {
        for (int i = -1; i <= 1; ++i) {
            vec2 c = cell + vec2(float(i), float(j));
            if (c.x < 0.0 || c.y < 0.0 || c.x >= grid.x || c.y >= grid.y) {
                continue;
            }
            vec4 n = lampAt(c);
            if (n.a <= 0.001) {
                continue;
            }
            vec2 o = (p - (c + 0.5));
            o.x *= aspect;
            float g = exp(-dot(o, o) * 5.5) * n.a;
            halo += (n.rgb / n.a) * g;
        }
    }
    halo *= 0.5 * (1.0 + 0.6 * boost);

    colour += halo * (1.0 - body);
    alpha = max(alpha, min(1.0, max(halo.r, max(halo.g, halo.b))));

    fragColor = vec4(colour, alpha) * qt_Opacity;
}
