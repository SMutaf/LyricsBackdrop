#version 440

// Bulbs all the way round a sign, one in three resting, and which one of the
// three moves round as the chase runs.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // The sign in units, how far in the bulbs stand, how many along its top
    // and down its side, and how far round the chase is.
    vec2 units;
    float inset;
    vec2 many;
    float chase;
    float px;
};

void bulb(inout vec4 c, vec2 p, float index) {
    float r = length(p);
    if (r > 64.0) return;
    float lit = mod(floor(index + 0.5) + floor(chase + 0.001), 3.0) > 1.5 ? 0.0 : 1.0;
    float k = r / 62.0;
    float halo = lit * (k < 0.35 ? mix(0.55, 0.18, k / 0.35) : mix(0.18, 0.0, clamp((k - 0.35) / 0.65, 0.0, 1.0)));
    c.rgb += vec3(1.0, 0.72, 0.34) * halo * 1.15;
    c.a = max(c.a, halo);
}

void glass(inout vec4 c, vec2 p, float index) {
    float r = length(p);
    if (r > 18.0) return;
    float lit = mod(floor(index + 0.5) + floor(chase + 0.001), 3.0) > 1.5 ? 0.0 : 1.0;
    float cup = 1.0 - smoothstep(16.5 - px, 16.5 + px, r);
    c = mix(c, vec4(0.106, 0.039, 0.031, 1.0), cup);
    c = mix(c, vec4(0.851, 0.671, 0.345, 1.0), 1.0 - smoothstep(0.9, 0.9 + 1.4 * px, abs(r - 16.0)));
    float t = clamp(length(p + vec2(3.0, 4.0)) / 15.0, 0.0, 1.0);
    vec3 on = t < 0.42 ? mix(vec3(1.0), vec3(1.0, 0.965, 0.84), t / 0.42)
              : t < 0.8 ? mix(vec3(1.0, 0.953, 0.80), vec3(1.0, 0.824, 0.455), (t - 0.42) / 0.38)
                        : mix(vec3(1.0, 0.824, 0.455), vec3(0.941, 0.647, 0.235), (t - 0.8) / 0.2);
    vec3 off = t < 0.5 ? mix(vec3(0.851, 0.647, 0.40), vec3(0.553, 0.353, 0.173), t / 0.5)
                       : mix(vec3(0.553, 0.353, 0.173), vec3(0.298, 0.165, 0.078), (t - 0.5) / 0.5);
    float ball = 1.0 - smoothstep(13.5 - px, 13.5 + px, r);
    c = mix(c, vec4(mix(off, on, lit), 1.0), ball);
    float spark = 1.0 - smoothstep(0.7, 1.2, length((p + vec2(4.0, 5.5)) / vec2(3.0, 2.0)));
    c = mix(c, vec4(1.0), spark * mix(0.4, 0.85, lit));
}

void main() {
    vec2 at = qt_TexCoord0 * units;
    vec2 span = units - 2.0 * inset;
    vec2 gap = span / many;
    vec4 c = vec4(0.0);
    for (int pass = 0; pass < 2; ++pass) {
        // Round from the top left corner, the way the chase runs.
        for (int k = -1; k <= 1; ++k) {
            float i = floor((at.x - inset) / gap.x + 0.5) + float(k);
            bool along = i >= 0.0 && i <= many.x;
            vec2 top = vec2(inset + i * gap.x, inset);
            vec2 foot = vec2(inset + i * gap.x, units.y - inset);
            float j = floor((at.y - inset) / gap.y + 0.5) + float(k);
            // The corners are the top's and the foot's.
            bool down = j >= 1.0 && j <= many.y - 1.0;
            vec2 right = vec2(units.x - inset, inset + j * gap.y);
            vec2 left = vec2(inset, inset + j * gap.y);
            float onFoot = many.x + many.y + (many.x - i);
            float onLeft = 2.0 * many.x + many.y + (many.y - j);
            if (pass == 0) {
                if (along) {
                    bulb(c, at - top, i);
                    bulb(c, at - foot, onFoot);
                }
                if (down) {
                    bulb(c, at - right, many.x + j);
                    bulb(c, at - left, onLeft);
                }
            } else {
                if (along) {
                    glass(c, at - top, i);
                    glass(c, at - foot, onFoot);
                }
                if (down) {
                    glass(c, at - right, many.x + j);
                    glass(c, at - left, onLeft);
                }
            }
        }
    }
    fragColor = vec4(min(c.rgb, vec3(1.0)), clamp(c.a, 0.0, 1.0)) * qt_Opacity;
}
