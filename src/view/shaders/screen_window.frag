#version 440

// The colours of a cover, melted, seen only through the shapes cut for them. Two of it
// lie over one another and turn slowly the opposite ways. The sheet the shapes are cut
// from throws a little shade along their edges, so that they stand out from it, and
// nothing behind them is as light as it is.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // The room of the shapes in units of the stage, and how many pixels a unit is.
    vec2 room;
    float pixel;
    // How far round each of the two is, how wide it is, and how far it has gone by.
    vec2 turns;
    vec2 sides;
    vec2 gone;
    vec4 sheet;
};

layout(binding = 1) uniform sampler2D seen;
layout(binding = 2) uniform sampler2D cut;

float lightOf(vec3 c) {
    return dot(c, vec3(0.299, 0.587, 0.114));
}

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

vec3 cover(vec2 p, float turn, float side) {
    float c = cos(turn), s = sin(turn);
    return texture(seen, vec2(c * p.x + s * p.y, c * p.y - s * p.x) / side + 0.5).rgb;
}

void main() {
    float open = texture(cut, qt_TexCoord0).a;
    vec2 p = (qt_TexCoord0 - 0.5) * room;
    vec3 colour = mix(cover(p + gone, turns.x, sides.x), cover(p - gone, turns.y, sides.y), 0.26);

    // What has been mixed is duller than what it was mixed of.
    colour = clamp(mix(vec3(lightOf(colour)), colour, 1.3), 0.0, 1.0);

    // As light as the sheet it would be taken for the sheet: the lighter a colour is, the
    // more of its light it gives up, and none is left with more than there may be. A
    // yellow is told from it by being yellow, and keeps more of it than a white.
    float high = max(max(colour.r, colour.g), colour.b);
    float full = smoothstep(0.08, 0.4, (high - min(min(colour.r, colour.g), colour.b)) / max(high, 0.01));
    float light = lightOf(colour), most = mix(0.68, 0.93, full) * lightOf(sheet.rgb), easy = mix(0.6, 0.8, full) * most;
    if (light > easy) {
        colour *= (easy + (most - easy) * (1.0 - exp(-(light - easy) / (most - easy)))) / light;
    }

    // How much of what lies towards the light, up and to the left, is sheet.
    float shade = 0.0;
    if (open > 0.0) {
        for (int i = 1; i <= 4; ++i) {
            vec2 d = float(i) * 3.5 / room;
            shade += 3.0 - texture(cut, qt_TexCoord0 + vec2(-0.45, -1.0) * d).a
                     - texture(cut, qt_TexCoord0 + vec2(-1.0, -0.35) * d).a
                     - texture(cut, qt_TexCoord0 + vec2(0.4, -0.9) * d).a;
        }
        shade /= 12.0;
    }
    colour *= 1.0 - 0.36 * shade;

    // So slow a change of colour would show its steps.
    vec2 at = floor(qt_TexCoord0 * room * pixel);
    colour += (hash(at) + hash(at + 71.0) - 1.0) / 255.0;
    fragColor = vec4(clamp(colour, 0.0, 1.0), 1.0) * open * qt_Opacity;
}
