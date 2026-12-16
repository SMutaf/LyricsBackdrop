#version 440

// The glass card: a slab of dark, clear glass with a rounded bevel, lying
// over whatever is behind it.
//
// The look follows the liquid glass of github.com/bilalgursen/liquid-glass
// (MIT) -- its card's numbers and the order its lens builds the light in --
// written here as a shader of our own:
//
// - What is behind is seen through the glass. Near the rim it is pulled in
//   towards the middle, steeply at the very edge and hardly at all a little
//   way in, the way the bevel of a thick pane bends it; then it is frosted
//   lightly, made half as vivid again, and covered by a dark grey tint so
//   that white words read on anything.
// - Light from above lies on the upper part of the face and fades out a
//   little below the middle.
// - Just inside the rim the bevel is shaded: a band along the inner edge, a
//   deeper ring where the bevel turns, heavier on the sides facing away from
//   the light.
// - The rim itself catches the light: a thin bright line, strongest on the
//   side facing the light and fainter round the back, with a glint on the
//   steep part of the bevel.
// - A white line at under half strength runs just inside the edge, and a
//   faint black one on the very edge, so the glass holds against any
//   wallpaper, light or dark.
//
// - Like the glass of a phone's newer system panels, the bevel is a lens:
//   what is behind is bent most where the bevel is steepest, over a wider
//   band than the pull at the very edge, so pictures near the rim stretch
//   and slide as the glass moves over them; and the bend splits the light a
//   little, red bent less and blue more, so there is a faint rainbow fringe
//   along the rim where what is behind has edges.
// - A thin film of colour plays along the rim on the side facing the light,
//   its colours running slowly round the card.
//
// Everything is worked out from the distance to the card's rounded edge, in
// pixels. Colours come in and go out premultiplied.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // The card's size and the corner's radius, in pixels.
    vec2 size;
    float radius;

    // How far the backdrop reaches past the card on each side, in pixels.
    float margin;

    // How deep the bevel is, in pixels, and how far it pulls what is behind
    // in at the very edge, also in pixels.
    float bevel;
    float pull;

    // How frosted: the blur's deviation, in pixels.
    float frost;

    // The tint over what is seen through, and how much of it.
    vec4 tintColour;
    float tintAmount;

    // How much more vivid what is seen through is made.
    float vivid;

    // How strong the light on the face, the shading inside the rim and the
    // light on the rim are.
    float sheen;
    float shade;
    float rim;

    // How much the bevel bends and splits the light, and the film of colour
    // on the rim: how strong, and how far its colours have run round, 0 to 1.
    float lens;
    float split;
    float film;
    float filmTurn;
};

layout(binding = 1) uniform sampler2D backdrop;

const float kTau = 6.2831853;
const float kGolden = 2.39996323;

// The distance from p to the edge of a rounded box of half-size b and corner
// r, centred on the origin: negative inside.
float roundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

vec2 half_() { return size * 0.5; }

float cornerRadius() { return min(radius, min(size.x, size.y) * 0.5); }

float shapeAt(vec2 p) { return roundedBox(p, half_(), cornerRadius()); }

// The backdrop at a point given in pixels from the card's centre, read from
// a copy as soft as asked.
vec3 behind(vec2 p, float level) {
    vec2 full = size + vec2(2.0 * margin);
    vec2 uv = (p + half_() + vec2(margin)) / full;
    vec4 c = textureLod(backdrop, clamp(uv, vec2(0.001), vec2(0.999)), level);
    return c.rgb;
}

// Lightly frosted: a gaussian of the given deviation, gathered from taps on a
// golden-angle spiral, each read from a copy about as soft as the gap between
// taps, so the frost is smooth while what is behind moves.
vec3 frosted(vec2 p, float sigma) {
    if (sigma < 0.5) {
        return behind(p, 0.0);
    }
    float level = max(log2(sigma * 0.8) - 0.5, 0.0);
    vec3 sum = vec3(0.0);
    float total = 0.0;
    for (int i = 0; i < 24; ++i) {
        float f = float(i) + 0.5;
        float r = sqrt(f / 24.0) * 2.5 * sigma;
        float a = f * kGolden;
        float w = exp(-0.5 * r * r / (sigma * sigma));
        sum += behind(p + r * vec2(cos(a), sin(a)), level) * w;
        total += w;
    }
    return sum / total;
}

// Darkening by k, as it looks on the screen's colours rather than on light.
vec3 darkened(vec3 colour, float k) {
    return colour * pow(clamp(k, 0.0, 1.0), 1.0 / 2.2);
}

void main() {
    vec2 p = qt_TexCoord0 * size - half_();
    float d = shapeAt(p);

    float aa = max(fwidth(d), 1e-3);
    float inside = 1.0 - smoothstep(-aa, aa, d);
    if (inside <= 0.0) {
        fragColor = vec4(0.0);
        return;
    }

    // Which way is out, and how far in from the edge.
    float e = 1.0;
    vec2 out_ = normalize(vec2(shapeAt(p + vec2(e, 0.0)) - d,
                               shapeAt(p + vec2(0.0, e)) - d) + vec2(1e-6));
    float depth = -d;

    // The bevel's height, rising from the edge to the flat face as a quarter
    // circle, and from its slope the face's tilt.
    float t = pow(clamp(depth / bevel, 0.0, 1.0), 1.0 / 1.4);
    float h = sqrt(1.0 - (1.0 - t) * (1.0 - t));
    float tilt = clamp(1.0 - h, 0.0, 1.0);

    // Pulled in towards the middle: all of it at the edge, falling away
    // steeply a little way in.
    float shortHalf = min(half_().x, half_().y);
    float near = clamp(1.0 - depth / (shortHalf * 0.7), 0.0, 1.0);
    float bend = pow(near, 12.0) * smoothstep(1.5, -0.5, d);
    vec2 towardsMiddle = -normalize(p + vec2(1e-4));
    vec2 seenAt = p + towardsMiddle * bend * pull;

    // The bevel as a lens: bent along its slope, across the whole bevel,
    // the most where it is steepest. The slope of a quarter circle rising
    // from the edge.
    float slope = clamp((1.0 - t) / max(h, 0.05), 0.0, 4.0) * 0.25;
    vec2 lensShift = out_ * slope * lens * bevel;
    seenAt += lensShift;

    // Frosted in the middle, clearer towards the rim, where the bend is
    // what shows. Near the rim, the three colours are bent by different
    // amounts.
    float clearer = pow(clamp(1.0 - depth / bevel, 0.0, 1.0), 1.3);
    float sigma = frost * mix(1.0, 0.3, clearer);
    vec3 glass;
    if (split > 0.0 && slope > 0.01) {
        vec2 apart = (towardsMiddle * bend * pull + lensShift) * split;
        glass = vec3(frosted(seenAt - apart, sigma).r,
                     frosted(seenAt, sigma).g,
                     frosted(seenAt + apart, sigma).b);
    } else {
        glass = frosted(seenAt, sigma);
    }

    // Half as vivid again, then the tint.
    float grey = dot(glass, vec3(0.2126, 0.7152, 0.0722));
    glass = max(mix(vec3(grey), glass, vivid), 0.0);
    vec3 tint = tintColour.a > 0.0 ? tintColour.rgb / tintColour.a : vec3(0.0);
    glass = mix(glass, tint, tintAmount);

    // Light on the upper part of the face, fading out below the middle and
    // a little towards the right.
    float down = p.y / half_().y;
    float across = p.x / half_().x;
    float top = (1.0 - smoothstep(-0.95, 0.35, down)) * (1.0 - across * 0.12);
    glass += vec3(1.0, 1.0, 0.96) * top * sheen * 0.16;

    // Shading inside the rim: which sides of the card this point is near.
    float up = clamp(-out_.y, 0.0, 1.0);
    float below = clamp(out_.y, 0.0, 1.0);
    float left = clamp(-out_.x, 0.0, 1.0);
    float right = clamp(out_.x, 0.0, 1.0);

    float band = smoothstep(-bevel * 0.19, -bevel * 0.024, d);
    glass = darkened(glass, 1.0 - band * (up + left * 0.6 + right * 0.3 + below * 0.15) * shade * 2.2);
    float deep = smoothstep(-bevel * 0.73, -bevel * 0.13, d);
    glass = darkened(glass, 1.0 - deep * left * shade * 2.0);
    float hx = (d + bevel * 0.45) / (bevel * 0.26);
    float ring = exp(-hx * hx);
    glass = darkened(glass, 1.0 - ring * (right * 0.9 + up * 0.5 + left * 0.4 + below * 0.3) * shade * 1.5);

    // Light on the rim, from the top left: a thin line, brightest where it
    // faces the light, fainter on the far side, and a glint on the steep
    // part of the bevel.
    vec2 light = normalize(vec2(-0.55, -1.0));
    float facing = clamp(dot(out_, light), 0.0, 1.0);
    float away = clamp(-dot(out_, light), 0.0, 1.0);
    float aimed = facing * facing * 0.9 + away * away * 0.45;
    float rimWidth = 1.1;
    float rimLine = 1.0 - smoothstep(0.0, rimWidth * 1.6, abs(d + rimWidth * 1.8));
    float glint = pow(tilt, 6.0);
    glass += vec3(1.0) * (rimLine * aimed + glint * facing * 0.6) * rim;

    // The film of colour on the rim: its hue running round the card with the
    // angle, and slowly round as it plays, on the side facing the light and
    // on the steep part of the bevel.
    float angle = atan(p.y, p.x) / kTau;
    vec3 hue = clamp(abs(fract(angle + filmTurn + vec3(0.0, 2.0 / 3.0, 1.0 / 3.0)) * 6.0 - 3.0) - 1.0, 0.0, 1.0);
    float onRim = exp(-pow((depth - bevel * 0.12) / (bevel * 0.1), 2.0));
    glass += (hue - 0.35) * onRim * (0.35 + facing * 0.65) * film * 0.35;

    // A white line at under half strength just inside the edge, and a faint
    // black one on the very edge.
    float line = 1.0 - smoothstep(0.35, 1.25, abs(depth - 1.4));
    glass = mix(glass, vec3(1.0), line * 0.45 * 0.6);
    float outline = 1.0 - smoothstep(0.0, 0.9, depth);
    glass = mix(glass, vec3(0.0), outline * 0.17);

    fragColor = vec4(clamp(glass, 0.0, 1.0), 1.0) * inside * qt_Opacity;
}
