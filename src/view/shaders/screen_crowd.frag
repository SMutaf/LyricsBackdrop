#version 440

// A full stand at night. Everybody in it holds up a card, and the ones whose card is
// part of a word turn it over.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 cards;
    vec4 lyrics;
    vec4 wave;
    // How many people across and down, and the stage in units.
    vec2 grid;
    vec2 room;
    // How long the line has been on, and since when the one before it is over; nothing
    // is left of that one where had is nothing.
    float since;
    float gone;
    float had;
    // How far the cards are let down, and where along the stand the wave is.
    float down;
    float along;
    float time;
};

// The two lines, a point for each person. How red it is says how much of the person is
// in a word, and how green when that word comes, in sixteenths of what is red a second.
layout(binding = 1) uniform sampler2D now;
layout(binding = 2) uniform sampler2D was;

const float kPi = 3.14159265;

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

// How much of a point is inside an ellipse.
float round_(vec2 u, vec2 middle, vec2 size, float soft) {
    vec2 d = (u - middle) / size;
    return clamp(0.5 - (length(d) - 1.0) * min(size.x, size.y) / soft, 0.0, 1.0);
}

vec3 clothOf(float a, float b) {
    // Most have come in the colours of the cards.
    vec3 other = mix(vec3(0.13, 0.17, 0.28), vec3(0.34, 0.13, 0.15), step(0.5, a));
    vec3 own = mix(cards.rgb * 0.95 + 0.07, lyrics.rgb * 0.80, step(0.72, a));
    return mix(own, other, step(0.66, b)) * (0.72 + 0.4 * a);
}

// One person and the card, over what is behind them. Their own place is one across and
// one down round u.
vec3 person(vec2 id, vec2 u, vec3 behind, float soft) {
    float a = hash(id + 3.0), b = hash(id + 71.0), x = (id.x + 0.5) / grid.x;

    // Whose turn in the wave it is.
    float up = exp(-pow((x + (a - 0.5) * 0.035 - along) / 0.055, 2.0));
    u.x += (a - 0.5) * 0.10 + 0.035 * sin(time * 1.7 + b * 40.0);
    u.y += (b - 0.5) * 0.10 + 0.045 * sin(time * (2.0 + b * 2.0) + a * 40.0) + up * 0.42;

    vec3 colour = behind, cloth = clothOf(a, b);
    vec3 skin = mix(vec3(0.88, 0.65, 0.50), vec3(0.42, 0.27, 0.19), b * b);
    vec3 hair = mix(vec3(0.07, 0.05, 0.05), vec3(0.36, 0.22, 0.12), step(0.7, a));
    // And here and there a cap.
    hair = mix(hair, wave.rgb, step(0.88, b));

    colour = mix(colour, cloth, round_(u, vec2(0.0, 0.52), vec2(0.44, 0.48), soft));
    // The arms, up beside the head for the wave and out to the card otherwise.
    float lift = max(up, 0.0);
    vec2 arm = vec2(abs(u.x) - mix(0.36, 0.30, lift), u.y - mix(0.30, -0.18, lift));
    colour = mix(colour, mix(cloth, skin, step(u.y, 0.0)), clamp(0.5 - (max(abs(arm.x) - 0.06, abs(arm.y) - 0.30)) / soft, 0.0, 1.0) * step(0.35, max(lift, down)));
    colour = mix(colour, hair, round_(u, vec2(0.0, -0.21), vec2(0.245, 0.21), soft));
    colour = mix(colour, skin, round_(u, vec2(0.0, -0.13), vec2(0.20, 0.165), soft));

    // Which side of the card is seen: the one of the last word until it is swept away
    // from the left, and the one of the next once its word is there.
    vec2 at = (id + 0.5) / grid;
    vec4 next = textureLod(now, at, 2.0);
    float old = had * step(0.5, textureLod(was, at, 2.0).r), new_ = step(0.5, next.r);
    float comes = next.g / max(next.r, 0.01) * 16.0;
    float away = clamp((gone - x * 0.32 - a * 0.10) / 0.22, 0.0, 1.0), on = clamp((since - comes - a * 0.12) / 0.24, 0.0, 1.0);
    float from = old, to = 0.0, turn = old > 0.5 ? away : 1.0;
    if (new_ > 0.5 && on > 0.0) {
        from = 0.0;
        to = 1.0;
        turn = on;
    }
    float tall = abs(cos(turn * kPi));
    vec3 paper = mix(cards.rgb, lyrics.rgb, turn > 0.5 ? to : from);
    // In the wave everybody turns to the third colour and back.
    paper = mix(paper, wave.rgb, step(0.5, up));
    tall *= mix(1.0, 0.25 + 0.75 * abs(up * 2.0 - 1.0), step(0.02, up));

    // Let down it is out of the way behind the people in front, and the wave has it up.
    float low = down * (1.0 - smoothstep(0.1, 0.6, up));
    float lean = (a - 0.5) * 0.20;
    vec2 v = u - vec2(0.0, 0.40 - 0.26 * up + 1.2 * low);
    v = vec2(v.x + v.y * lean, v.y - v.x * lean);
    float edge = max(abs(v.x) - 0.465, abs(v.y) - 0.43 * tall);
    float card = clamp(0.5 - edge / soft, 0.0, 1.0);
    paper *= (0.88 + 0.18 * b) * (0.62 + 0.38 * tall) * (1.02 - 0.22 * v.y);
    return mix(colour, paper, card);
}

void main() {
    vec2 uv = qt_TexCoord0;
    // The nearer rows are lower and larger, and the stand is a little wider there.
    vec2 q = vec2((uv.x - 0.5) / mix(0.95, 1.06, uv.y) + 0.5, uv.y * (1.0 + 0.14 * (1.0 - uv.y))) * grid;
    float soft = clamp(fwidth(q.y) * 1.2, 0.02, 0.5);
    vec2 id = floor(q), f = q - id - 0.5;

    // Everybody stands before the ones behind them and hides their feet, so each point
    // has two people to ask.
    vec2 row = vec2(0.0, f.y > 0.0 ? 1.0 : 0.0), back = id + row - vec2(0.0, 1.0), front = id + row;
    vec3 colour = person(back, f - row + vec2(0.0, 1.0), vec3(0.045, 0.055, 0.085), soft);
    colour = person(front, f - row, colour, soft);

    // Floodlight, in two beams that cross.
    float light = 0.66 + 0.34 * smoothstep(1.1, 0.1, length((uv - 0.5) * vec2(1.0, 0.9)));
    light += 0.16 * exp(-pow((uv.x - 0.22 - uv.y * 0.16) * 5.0, 2.0)) + 0.16 * exp(-pow((uv.x - 0.78 + uv.y * 0.16) * 5.0, 2.0));
    colour *= light;
    // Somebody takes a picture.
    float flash = step(0.9995, hash(id + 13.0 * floor(time * 5.0)));
    colour += flash * smoothstep(0.6, 0.0, length(f)) * 1.1;

    // The roof and its lamps.
    float tall = room.x / room.y;
    colour = mix(colour, vec3(0.030, 0.038, 0.055), smoothstep(0.062, 0.056, uv.y));
    float lamps = floor(tall * 5.0 + 0.5), nearest = (floor(uv.x * lamps) + 0.5) / lamps;
    vec2 d = vec2((uv.x - nearest) * tall, uv.y - 0.028) * 9.0;
    colour += vec3(1.0, 0.97, 0.88) * (exp(-dot(d, d) * 26.0) * 0.95 + exp(-length(d) * 2.6) * 0.17);
    fragColor = vec4(colour, 1.0) * qt_Opacity;
}
