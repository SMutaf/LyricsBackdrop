#version 440
#extension GL_GOOGLE_include_directive : require

// A split-flap board. Every tile is two halves on a hinge; to change its letter
// the upper half falls forward, showing the top of the next letter behind it, and
// lands as that letter's lower half.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 ink;
    vec4 ground;
    // How many tiles across and down, and one of them in pixels.
    vec2 grid;
    vec2 tile;
    // How many letters across and down the picture of them.
    vec2 sheetGrid;
    float gap;
    float drum;
    float age;
    float most;
    float flap;
    float last;
    float sweep;
    vec4 told;
};

// Which letter each tile had, and which it has; and in blue when that one is sung.
layout(binding = 1) uniform sampler2D had;
layout(binding = 2) uniform sampler2D has;
layout(binding = 3) uniform sampler2D letters;

const float kPi = 3.14159265;

#include "sung.glsl"

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

float place(vec4 at) { return floor(at.r * 255.0 + 0.5) + 256.0 * floor(at.g * 255.0 + 0.5); }

// How much of a pixel is tile: round at its corners, split along the hinge, with
// a notch on either side where the flap hangs.
float plate(vec2 at) {
    vec2 half_ = tile * 0.5, p = abs(at - half_);
    float round_ = tile.x * 0.075;
    vec2 q = p - half_ + round_;
    float edge = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - round_;
    float split = max(0.75, tile.y * 0.007) - p.y;
    vec2 n = p - vec2(half_.x - tile.x * 0.035, tile.y * 0.05);
    float notch = min(n.x, -n.y);
    return clamp(0.5 - max(edge, max(split, notch)), 0.0, 1.0);
}

vec3 face(float letter, vec2 at, float own) {
    float v = clamp(at.y / tile.y, 0.0, 1.0);
    vec3 colour = v < 0.5 ? mix(vec3(0.172, 0.170, 0.172), vec3(0.135, 0.134, 0.137), v * 2.0)
                          : mix(vec3(0.104, 0.103, 0.106), vec3(0.082, 0.081, 0.084), v * 2.0 - 1.0);
    // No two are quite as old, and the light catches the upper edge.
    colour *= 0.95 + 0.10 * own;
    colour += 0.07 * (1.0 - smoothstep(0.0, max(1.5, tile.y * 0.014), at.y - 0.5));

    vec2 on = clamp(at, vec2(0.5), tile - 0.5);
    vec2 from = vec2(mod(letter, sheetGrid.x), floor(letter / sheetGrid.x + 0.001)) * tile;
    float wet = texture(letters, (from + on) / (sheetGrid * tile)).a;
    return mix(colour, ink.rgb * (v < 0.5 ? 1.0 : 0.93), wet);
}

void main() {
    vec2 pitch = tile + gap, p = qt_TexCoord0 * (grid * pitch - gap) + gap * 0.5;
    vec2 cell = clamp(floor(p / pitch), vec2(0.0), grid - 1.0), at = p - cell * pitch - gap * 0.5;

    vec2 dot_ = (cell + 0.5) / grid;
    vec4 next_ = texture(has, dot_);
    float from = place(texture(had, dot_)), to = place(next_), begun = age;
    float own = hash(cell + 7.0);

    // A letter that is not sung yet leaves its tile blank, which is the first of the drum.
    // The first ones of a line are too soon for that.
    float ago = since(vec4(1.0, next_.b, 0.0, 1.0), told);
    if (told.w > 0.0) {
        bool later = next_.b * told.w > 0.45;
        begun = later && ago < 0.0 ? age : max(ago, 0.0);
        from = later && ago >= 0.0 ? 0.0 : from;
        to = later && ago < 0.0 ? 0.0 : to;
    }

    // Round the drum to the letter, the last few flaps only where that is long.
    float ahead = min(mod(to - from + drum, drum), most);
    float gone = begun - sweep * (0.70 * cell.x / grid.x + 0.18 * cell.y / grid.y + 0.12 * hash(cell + 31.0));
    float whole = (ahead - 1.0) * flap + last;

    // The letter being left, the one coming, and how far the flap has fallen from
    // standing at nothing through edge-on at a half.
    float old = to, next = to, turn = 1.0;
    if (ahead > 0.5 && gone < whole) {
        float n = clamp(floor(gone / flap), 0.0, ahead - 1.0);
        float u = clamp((gone - n * flap) / (n > ahead - 1.5 ? last : flap), 0.0, 1.0);
        old = n < 0.5 ? from : mod(to - ahead + n + drum, drum);
        next = mod(to - ahead + n + 1.0 + drum, drum);
        turn = u * u;
    } else if (ahead > 0.5) {
        // Landed, it lifts once more.
        float b = (gone - whole) / 0.10;
        turn = b < 1.0 ? 1.0 - 0.09 * sin(b * kPi) * (1.0 - b) : 1.0;
    }

    float up = tile.y * 0.5 - at.y, middle = tile.x * 0.5;
    bool upper = up > 0.0;
    float dim = upper ? 1.0 - 0.6 * max(0.0, 1.0 - turn * 2.0) : 1.0 - 0.5 * sin(min(1.0, turn * 2.0) * kPi * 0.5);
    if (turn >= 1.0) { dim = 1.0; }
    vec3 colour = mix(ground.rgb, face(upper ? next : (turn < 1.0 ? old : to), at, own) * dim, plate(at));

    if (turn < 1.0 && (turn < 0.5) == upper) {
        // The flap itself, seen from a few tiles away as it swings through.
        float far = tile.y * 6.5, c = max(abs(cos(turn * kPi)), 0.001), s = sin(turn * kPi);
        float r = abs(up) / (c + abs(up) * s / far);
        vec2 on = vec2(middle + (at.x - middle) * (1.0 - r * s / far), tile.y * 0.5 + (upper ? -r : r));
        float light = upper ? 1.0 - 1.3 * turn : 1.0 - 1.1 * (1.0 - turn);
        colour = mix(colour, face(upper ? old : next, on, own) * light, plate(on));
    }
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
