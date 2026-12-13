#version 440

// Holographic foil: a sheet of silver that splits light into bands of
// colour, the bands shifting as the card tips, with a bright streak where
// the light falls straight back and a scatter of glints.
//
// The bands run across the card on a slant and ripple a little, the way the
// embossing of a foil card is never quite even; how far the card is tipped
// moves them along. Kept to the half of the colour wheel foil shows most --
// the pastel cyans, violets, pinks and golds -- and mixed with silver, so it
// reads as metal and not as a rainbow.
//
// Given a tint, the bands are drawn in shades of that one colour instead --
// darker and lighter by turns, as a coloured foil catches the light -- so a
// card can wear the colours of its album.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    vec2 size;
    // How far the card is tipped, from minus one to one.
    float tilt;
    // Seconds, for the glints.
    float time;
    // How much of the colour shows over the silver.
    float strength;
    // The one colour to draw the bands in, and how far to: nought for the
    // rainbow, one for the colour alone.
    vec4 tint;
    float tintAmount;
};

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

vec3 band(float t) {
    // Four stops of foil, round and round.
    vec3 cyan = vec3(0.62, 0.92, 1.0);
    vec3 violet = vec3(0.78, 0.68, 1.0);
    vec3 pink = vec3(1.0, 0.7, 0.86);
    vec3 gold = vec3(1.0, 0.9, 0.62);
    t = fract(t) * 4.0;
    if (t < 1.0) return mix(cyan, violet, smoothstep(0.0, 1.0, t));
    if (t < 2.0) return mix(violet, pink, smoothstep(1.0, 2.0, t));
    if (t < 3.0) return mix(pink, gold, smoothstep(2.0, 3.0, t));
    return mix(gold, cyan, smoothstep(3.0, 4.0, t));
}

void main() {
    vec2 uv = qt_TexCoord0;
    float aspect = size.x / max(1.0, size.y);
    vec2 p = vec2(uv.x * aspect, uv.y);

    float along = p.x * 0.9 + p.y * 1.3 + 0.035 * sin(p.y * 23.0 + p.x * 7.0) + tilt * 0.6;
    vec3 colour = band(along * 1.4);

    // The same bands as light and shade of the tint.
    float wave = 0.5 + 0.5 * sin(along * 1.4 * 6.2831853);
    vec3 tinted = mix(tint.rgb * 0.7, mix(tint.rgb, vec3(1.0), 0.6), wave);
    colour = mix(colour, tinted, clamp(tintAmount, 0.0, 1.0));

    // Silver under it, lighter towards the streak.
    float streak = exp(-pow((p.x - p.y * 0.55 - 0.15 - tilt * 0.55) * 3.2, 2.0));
    vec3 silver = vec3(0.74, 0.76, 0.8) + 0.2 * streak;
    vec3 foil = mix(silver, colour, strength) + vec3(0.25) * streak * strength;

    // Glints: one cell in a hundred or so lights up for a moment.
    vec2 cell = floor(uv * size / 6.0);
    float seed = hash(cell);
    float blink = smoothstep(0.985, 1.0, seed)
                  * max(0.0, sin(time * (1.5 + seed * 3.0) + seed * 40.0));
    vec2 inCell = fract(uv * size / 6.0) - 0.5;
    float star = blink * max(0.0, 1.0 - length(inCell) * 2.6);
    foil += vec3(star);

    fragColor = vec4(foil, 1.0) * qt_Opacity;
}
