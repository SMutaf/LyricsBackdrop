#version 440

// The spectrum's glass look: rounded bars of coloured glass standing on the
// floor of the row, clear at the foot, where the wallpaper shows through
// them, and full of colour at the top; light down the left of each, light
// carried through to its right, and a lit cap. A kick brightens the light the
// row throws on the wall and sends a gleam along it from one end to the
// other; the hi-hat glitters in the caps.

layout(location = 0) in vec4 v_colour;
layout(location = 1) in vec2 v_inside;
layout(location = 2) in vec4 v_bar;

layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // The drums: the kick as it dies away, how long ago it struck in
    // seconds, and the hi-hat.
    float kick;
    float since;
    float hat;

    // A clock, for what glitters, and how loud the row is altogether.
    float seconds;
    float heard;

    // How much light the row throws, how light the wallpaper behind it is,
    // how tall the tallest bar can stand, and how much of the row's own
    // measure one pixel is.
    float glow;
    float wall;
    float tallest;
    float perPixel;
};

float hash21(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

float boxed(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + r;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
}

// One colour laid over another, both as light adds and multiplied by how much
// they cover.
vec4 over(vec4 under, vec3 colour, float cover) {
    return vec4(colour * cover + under.rgb * (1.0 - cover), cover + under.a * (1.0 - cover));
}

void main() {
    // As light adds rather than as the eye has it.
    vec3 tint = pow(max(v_colour.rgb, 0.0), vec3(2.2));
    float tall = v_bar.y;
    float level = v_bar.z;
    float along = v_bar.w;

    float n = hash21(gl_FragCoord.xy + along * 917.0) + hash21(gl_FragCoord.xy + along * 311.0 + 17.31) - 1.0;
    vec4 drawn = vec4(0.0);

    if (v_bar.x < 0.0) {
        // The light on the wall. Laid over one another these add up as light
        // does, so the row's is one light however many it is drawn in.
        float reach = 52.0 + 16.0 * kick;
        float d = length(vec2(v_inside.x, max(v_inside.y - tall, 0.0)));
        float g = exp(-d * d / (reach * reach)) * level * smoothstep(0.02, 0.4, level) * -v_bar.x / 30.0;
        float much = 1.0 - exp(-g * (0.34 + 0.30 * kick) * (0.35 + 1.6 * glow) * mix(0.62, 0.42, wall));
        float rise = 1.0 - smoothstep(tallest * 0.75, tallest * 1.12 + 130.0, v_inside.y);

        // Over a light wallpaper light cannot be seen, so there the row
        // deepens the wall a little instead, in its own colour.
        drawn = over(drawn, tint * mix(1.0, 0.34, wall), much * rise);
    } else {
        float half_ = v_bar.x;
        float corner = min(half_, 22.0);

        // Down past the floor, so the foot is square where it stands.
        vec2 q = vec2(v_inside.x, v_inside.y - tall * 0.5 + corner);
        vec2 size = vec2(half_, tall * 0.5 + corner);
        float d = boxed(q, size, corner);

        float shade = exp(-max(boxed(q + vec2(-3.0, 4.0), size, corner), 0.0) / 7.0);
        drawn = over(drawn, vec3(0.0), 0.22 * shade * smoothstep(-0.5, 0.5, d));

        float nx = clamp(v_inside.x / half_, -1.0, 1.0);
        float v = clamp(v_inside.y / tall, 0.0, 1.0);
        float tip = clamp((v_inside.y - (tall - corner)) / corner, 0.0, 1.0);
        vec3 normal = normalize(vec3(nx, tip * 1.1, sqrt(max(1.0 - nx * nx * 0.92, 0.06))));

        // The gleam a kick sends along the row.
        float gleam = (along - since * 1.7) / 0.10;
        gleam = exp(-gleam * gleam) * exp(-since * 1.9) * (0.4 + 0.6 * heard);

        float full = mix(0.50, 0.94, pow(v, 1.15));
        vec3 glass = tint * mix(0.66, 1.18, v) * (0.88 + 0.30 * level + 0.55 * gleam);
        glass *= 0.80 + 0.34 * normal.z;
        float left = smoothstep(-0.98, -0.42, nx) * smoothstep(0.06, -0.40, nx);
        glass += vec3(1.0, 0.96, 0.92) * left * left * 0.46 * (0.25 + 0.75 * v);
        float right = smoothstep(0.45, 0.98, nx);
        glass += tint * right * right * 0.55;
        float glint = 0.40 + 0.35 * gleam + 0.5 * hat * hash21(vec2(along * 613.0, floor(seconds * 12.0)));
        glass += vec3(1.0, 0.95, 0.88) * tip * tip * tip * glint;

        // The light down its side covers what is behind it, as light on
        // glass does.
        full = clamp(full + left * left * 0.30 + right * right * 0.16 + 0.20 * gleam, 0.0, 0.97);
        float soft = 0.55 * perPixel;
        drawn = over(drawn, min(glass, 1.0), full * smoothstep(soft, -soft, d));
    }

    // Handed over as the eye has it, multiplied by how much it covers, and
    // dithered, so that soft light does not band.
    float cover = clamp(drawn.a + n * step(0.002, drawn.a) * 1.5 / 255.0, 0.0, 1.0);
    vec3 colour = drawn.a > 1e-4 ? drawn.rgb / drawn.a : vec3(0.0);
    colour = clamp(pow(clamp(colour, 0.0, 1.0), vec3(1.0 / 2.2)) + n / 255.0, 0.0, 1.0);
    fragColor = vec4(colour * cover, cover) * qt_Opacity;
}
