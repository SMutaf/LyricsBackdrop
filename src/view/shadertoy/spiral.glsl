// Spiral Galaxy: the picture. A galaxy hung over the desktop, bringing no
// more of the night with it than its own light needs.
//
// Written for this application, GPL as the rest of it: it is not the Galaxy
// theme, which is somebody else's shader under a licence of its own, and has
// none of it.
//
// The galaxy itself -- arms wound as a logarithmic spiral, dust along their
// inner edge, clouds and knots of new stars -- is worked out once, face on,
// in Buffer A (spiral_sim.glsl), which is the heavy part. Here it is tilted,
// turned and lit, and the stars are put in.
//
// What it hears: the spectrum lies across it from the middle out, the bass
// lighting the core and the treble the ends of the arms; it turns with the
// flow's clock, faster in the loud part of a song and with a push on every
// kick; the kick flares in the core and runs out through the arms as a ring;
// and the hi-hat makes the stars twinkle.
//
// iChannel0 is Buffer A. lw_options.y, z and w are where it is and how big.

vec4 kept(int x, int y) {
    return texelFetch(iChannel0, ivec2(x, y), 0);
}

vec4 barAt(int bar) {
    bar = clamp(bar, 0, 63);
    return kept(bar % 32, 1 + bar / 32);
}

// Four colours of the cover, light to dark, and everything between them.
vec3 pal(float t) {
    t = clamp(t, 0.0, 1.0) * 3.0;
    int i = int(min(floor(t), 2.0));
    return mix(kept(4 + i, 0).rgb, kept(5 + i, 0).rgb, smoothstep(0.0, 1.0, t - float(i)));
}

float hash21(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

// What is drawn so far, its colour already multiplied by how much of the
// wallpaper it covers; and one more thing laid over it.
vec4 over(vec4 under, vec3 colour, float cover) {
    return vec4(under.rgb * (1.0 - cover) + colour * cover, under.a + cover * (1.0 - under.a));
}

// How light the wallpaper is, for what has to be drawn otherwise over a light
// one: nought for a dark one, one for a light one, and nought where the theme
// is told not to let it through, which leaves it on black.
float wallIsLight() {
    return lw_seeThrough > 0.5 ? smoothstep(0.42, 0.72, lw_scene.z) : 0.0;
}

// Handed over: the colour alone, as the eye has it rather than as light adds,
// with how much it covers; dithered, so soft light does not band.
vec4 handed(vec4 drawn, vec2 pixel) {
    float n = hash21(pixel) + hash21(pixel + 17.31) - 1.0;
    float cover = clamp(drawn.a + n * step(0.002, drawn.a) * 2.0 / 255.0, 0.0, 1.0);
    vec3 colour = drawn.a > 1e-3 ? drawn.rgb / drawn.a : vec3(0.0);
    vec3 seen = pow(clamp(colour, 0.0, 1.0), vec3(1.0 / 2.2)) + n / 255.0;

    // Not to be seen through: the same, laid on black here.
    return lw_seeThrough > 0.5 ? vec4(seen, cover) : vec4(seen * cover, 1.0);
}

const float WHOLE = 0.80;

// Half the width of the piece of sky Buffer A holds, and how far out the arms
// reach; see spiral_sim.glsl.
const float HELD = 0.70;
const float REACH = 0.50;
const float TILT = 0.44;

vec4 discAt(vec2 d) {
    vec2 uv = d / (2.0 * HELD) + 0.5;
    if (uv.x <= 0.0 || uv.x >= 1.0 || uv.y <= 0.0 || uv.y >= 1.0) return vec4(0.0);
    float rows = iChannelResolution[0].y;
    float y = mix(5.0, rows - 1.0, uv.y) / rows;
    return textureLod(iChannel0, vec2(uv.x, y), 0.0);
}

// How much of the galaxy's own measure one pixel is.
float pixel = 0.001;

// Stars, one at most to a square, so that a pixel looks at one square only.
// One smaller than a pixel is drawn as large as a pixel and as much fainter,
// so that a small picture is not all stars.
float stars(vec2 p, float fine, float few, float seed, float twinkle) {
    vec2 g = p * fine;
    vec2 at = floor(g);
    float m = hash21(at + seed * 3.1);
    if (m < few) return 0.0;
    float bright = pow((m - few) / (1.0 - few), 3.0);
    vec2 where = 0.28 + 0.44 * vec2(hash21(at + seed + 11.0), hash21(at + seed + 47.0));
    float own = mix(0.040, 0.085, bright);
    float wide = max(own, 0.75 * fine * pixel);
    float d = length(g - at - where);
    float blink = 1.0 + twinkle * (hash21(at + floor(iTime * 9.0)) - 0.35);
    return exp(-d * d / (wide * wide)) * own / wide * min(1.0, 1.6 * own / wide) * (0.30 + 1.3 * bright) * max(blink, 0.0);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 centre = lw_options.w > 0.0 ? lw_options.yz : vec2(0.5, 0.415);
    float size = lw_options.w > 0.0 ? lw_options.w / WHOLE : 1.0;
    vec2 p = (fragCoord - vec2(centre.x, 1.0 - centre.y) * iResolution.xy) / iResolution.y / size;

    pixel = 1.0 / (iResolution.y * size);

    fragColor = vec4(0.0);
    float ca = cos(-0.42);
    float sa = sin(-0.42);
    vec2 q = vec2(ca * p.x - sa * p.y, sa * p.x + ca * p.y);
    float oval = length(vec2(q.x, q.y / 0.61)) / REACH;
    if (oval > 1.66) return;

    vec4 state = kept(0, 0);
    vec4 more = kept(2, 0);
    float kick = state.z;
    float since = state.w;
    float light = wallIsLight();
    float glow = lw_tint.a;

    vec2 d = vec2(q.x, q.y / TILT);
    float r = length(d);
    float x = r / REACH;

    // Turned as one piece, which is how the arms of a galaxy do turn.
    float turn = -(more.x + state.x) * 0.055;
    float ct = cos(turn);
    float st = sin(turn);
    vec2 on = vec2(ct * d.x - st * d.y, st * d.x + ct * d.y);
    vec4 disc = discAt(on);

    // The spectrum, from the middle out; two bars' worth wide, so it is
    // light moving in the arms and not rings drawn on them.
    float at = clamp(x * 0.92, 0.0, 1.0) * 60.0;
    float heard = 0.0;
    for (int i = -1; i <= 2; ++i) heard += barAt(int(at) + i).x * (i == 0 || i == 1 ? 0.32 : 0.18);

    // The ring a kick sends out through it.
    float ring = (x - since * 1.35) / 0.13;
    ring = exp(-ring * ring) * exp(-since * 1.5) * (0.5 + 0.5 * state.y);

    float played = 0.62 + 1.05 * heard + 0.20 * state.y + 1.15 * ring;

    // The colours of a galaxy, leaning to the cover's.
    vec3 near = mix(vec3(1.0, 0.61, 0.35), pal(0.0), 0.5);
    vec3 inner = mix(vec3(0.24, 0.28, 1.00), pal(1.0) * 1.4, 0.45);
    vec3 outer = mix(vec3(0.79, 0.16, 0.72), pal(0.70) * 1.15, 0.60);
    vec3 arms = mix(inner, outer, disc.a);
    arms = mix(arms, near, smoothstep(0.34, 0.02, x));

    vec3 g = arms * disc.r * 2.0 * played;
    float knots = stars(on + 3.0, 30.0, 0.86, 4.0, 0.0) * disc.b * smoothstep(0.14, 0.32, x);
    g += mix(vec3(1.0, 0.13, 0.30), pal(0.34), 0.5) * knots * (0.65 + 1.3 * heard + ring);
    g *= mix(vec3(1.0), vec3(0.30, 0.20, 0.20), disc.g);

    // The core, which the bass and the kick light.
    float core = exp(-pow(length(vec2(q.x, q.y / 0.74)) / 0.052, 1.25)) * 2.5
                 + exp(-length(vec2(q.x, q.y / 0.62)) / (0.052 + 0.018 * kick)) * (0.75 + 0.9 * kick * (0.4 + glow));
    g += mix(vec3(1.0, 0.72, 0.40), near, 0.4) * core * (0.52 + 0.30 * kept(3, 0).x + 0.28 * kick);

    float twinkle = 0.35 + 1.3 * more.z;
    float round_ = smoothstep(1.60, 0.5, oval);
    g += vec3(0.86, 0.90, 1.0)
         * (stars(on, 105.0, 0.62, 1.0, twinkle) * 1.2 * (disc.b * 0.8 + 0.12 * smoothstep(1.2, 0.5, x)) * (0.7 + heard)
            + stars(p, 62.0, 0.86, 7.0, twinkle) * 1.1 * round_
            + stars(p, 22.0, 0.90, 12.0, twinkle) * 1.5 * round_);
    g = 1.0 - exp(-g * (1.12 + 0.5 * glow));

    // The night it brings: only as much as its light needs, less over a dark
    // wallpaper than a light one.
    float bright = max(g.r, max(g.g, g.b));
    float night = smoothstep(1.36, 0.56, oval);
    night = night * night * (3.0 - 2.0 * night);
    float dark = mix(0.78 * night, 0.95 * night, light);
    vec3 deep = mix(vec3(0.0010, 0.0013, 0.0072), vec3(0.0009, 0.0020, 0.0160), light);

    float open = (1.0 - dark) * (1.0 - bright * 0.80);
    vec4 drawn = vec4(deep * dark * (1.0 - bright * 0.65) + g, max(1.0 - open, bright));
    fragColor = handed(drawn, fragCoord);
}
