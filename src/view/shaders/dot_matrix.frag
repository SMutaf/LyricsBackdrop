#version 440

// A board of round lamps on a square grid, lit where what is drawn under it
// is drawn.
//
// Each lamp looks at what is under its own middle and a little round it, and
// is lit as brightly and in the colour of what it finds there; where it finds
// nothing it stays a dim, unlit lamp. Lit lamps throw a little light past
// their rim. A rectangle may be left out, for something else drawing its own
// lamps on the same grid there.
//
// Asked to, each lit lamp instead takes the colour that stands out most from
// what is behind it on the desktop: the opposite hue, light on dark and dark
// on light, so the board reads on any wallpaper.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // The item's size and the distance from one lamp to the next, in pixels.
    vec2 size;
    float pitch;

    // An unlit lamp, premultiplied.
    vec4 off;

    // Left out: x, y, width and height in pixels; no width, nothing.
    vec4 hole;

    // How far lit lamps stand out from what is behind them, 0 to 1, and
    // where this item is in the picture of it: x, y, width and height as
    // shares of it.
    float against;
    vec4 within;
};

layout(binding = 1) uniform sampler2D source;
layout(binding = 2) uniform sampler2D behind;

vec3 hsl2rgb(vec3 c) {
    vec3 rgb = clamp(abs(mod(c.x * 6.0 + vec3(0.0, 4.0, 2.0), 6.0) - 3.0) - 1.0, 0.0, 1.0);
    return c.z + c.y * (rgb - 0.5) * (1.0 - abs(2.0 * c.z - 1.0));
}

vec3 rgb2hsl(vec3 c) {
    float hi = max(max(c.r, c.g), c.b);
    float lo = min(min(c.r, c.g), c.b);
    float l = (hi + lo) * 0.5;
    float d = hi - lo;
    if (d < 1e-5) {
        return vec3(0.0, 0.0, l);
    }
    float s = d / (1.0 - abs(2.0 * l - 1.0));
    float h;
    if (hi == c.r) {
        h = mod((c.g - c.b) / d, 6.0);
    } else if (hi == c.g) {
        h = (c.b - c.r) / d + 2.0;
    } else {
        h = (c.r - c.g) / d + 4.0;
    }
    return vec3(h / 6.0, s, l);
}

// The colour that stands out most from what is behind: the opposite hue,
// rich, and as far from it in brightness as a lamp can be -- near white on
// anything darkish, deep on anything lightish. Judged by how bright the eye
// finds it, not by its lightness: a saturated orange is bright and wants a
// deep lamp, where its lightness alone would say middling. Behind grey, where
// there is no hue to turn from, the lamp keeps its own.
vec3 standOut(vec3 own, vec3 back) {
    vec3 b = rgb2hsl(back);
    vec3 o = rgb2hsl(own);
    float seen = dot(back, vec3(0.2126, 0.7152, 0.0722));
    float hue = b.y < 0.15 ? o.x : fract(b.x + 0.5);
    float light = seen < 0.4 ? mix(0.8, 0.9, 1.0 - seen / 0.4) : mix(0.2, 0.1, (seen - 0.4) / 0.6);
    return hsl2rgb(vec3(hue, max(0.85, o.y), light));
}

void main() {
    vec2 at = qt_TexCoord0 * size;

    if (hole.z > 0.0 && at.x >= hole.x && at.y >= hole.y
        && at.x < hole.x + hole.z && at.y < hole.y + hole.w) {
        fragColor = vec4(0.0);
        return;
    }

    vec2 cell = floor(at / pitch);
    vec2 middle = (cell + 0.5) * pitch;

    // What is under the lamp: its middle and four points round it, so a thin
    // stroke passing between two lamps still lights one.
    vec2 texel = 1.0 / size;
    float r = pitch * 0.18;
    vec4 found = texture(source, middle * texel);
    vec4 a = texture(source, (middle + vec2(r, 0.0)) * texel);
    vec4 b = texture(source, (middle - vec2(r, 0.0)) * texel);
    vec4 c = texture(source, (middle + vec2(0.0, r)) * texel);
    vec4 d = texture(source, (middle - vec2(0.0, r)) * texel);
    vec4 best = found;
    if (a.a > best.a) best = a;
    if (b.a > best.a) best = b;
    if (c.a > best.a) best = c;
    if (d.a > best.a) best = d;

    float lit = smoothstep(0.22, 0.6, best.a);
    vec3 colour = best.a > 0.001 ? best.rgb / best.a : vec3(0.0);
    if (against > 0.0) {
        vec3 back = texture(behind, within.xy + (middle / size) * within.zw).rgb;
        colour = mix(colour, standOut(colour, back), against);
    }

    // The lamp's disc, its edge a pixel soft, and the light past its rim.
    // Lamps standing out from the wallpaper are a little larger, so less of
    // the wallpaper shows between them to muddle their colour.
    float radius = pitch * mix(0.4, 0.46, against);
    float away = length(at - middle);
    float disc = 1.0 - smoothstep(radius - 1.0, radius, away);
    float halo = exp(-max(0.0, away - radius) / (pitch * 0.18)) * 0.35;

    vec4 lamp = mix(off, vec4(colour * 1.08, 1.0), lit) * disc;
    lamp += vec4(colour, 1.0) * lit * halo * (1.0 - disc);

    fragColor = lamp * qt_Opacity;
}
