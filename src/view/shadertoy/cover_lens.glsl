// Cover Lens: the song's cover seen through a lens, the spectrum standing
// round it, and the time gone by as a fine line between the two.
//
// Written for this application, GPL as the rest of it. The cover is flat in
// the middle and bends at the rim, as a thick glass over a picture does. Each
// bar round it is drawn twice: as it is now, bright, and as it was a moment
// ago, left hanging as light. The low notes are at the top and the high ones
// meet at the foot, the same on both sides.
//
// What it hears, from stage_sim.glsl: a hundred and thirty-two bars from its
// sixty-four bands, each against its own recent loudness; a kick swells the
// lens, brightens the light round it and sends one fine ring out from it.
//
// iChannel0 is Buffer A, iChannel3 the cover. lw_options.x is nought when the
// cover is not to be shown, and y, z, w are where the whole is and how big;
// lw_scene.x is how far through the song it is.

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

const float PI = 3.14159265;
const float COUNT = 132.0;

// The lens, and where the bars start, in the pixels of a screen 1080 tall
// with the whole at its own size.
const float LENS = 176.0;
const float FOOT = 214.0;
const float WHOLE = 0.74;
const float EDGE = 620.0;

float boxed(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + r;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
}

vec3 coverAt(vec2 uv) {
    return pow(textureLod(iChannel3, clamp(uv, 0.002, 0.998), 0.0).rgb, vec3(2.2));
}

// Nought at the top to one at the foot: the bands between, smoothly.
vec2 levelAt(float w) {
    float at = clamp(w, 0.0, 1.0) * 62.0;
    return mix(barAt(int(at)).xy, barAt(int(at) + 1).xy, fract(at));
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 centre = lw_options.w > 0.0 ? lw_options.yz : vec2(0.5, 0.41);
    float size = lw_options.w > 0.0 ? lw_options.w / WHOLE : 1.0;
    float unit = iResolution.y / 1080.0 * size;
    vec2 p = (fragCoord - vec2(centre.x, 1.0 - centre.y) * iResolution.xy) / unit;
    float r = length(p);

    fragColor = vec4(0.0);
    if (r > EDGE) return;

    vec4 state = kept(0, 0);
    vec4 bands = kept(3, 0);
    float kick = state.z;
    float since = state.w;
    float light = wallIsLight();
    float glow = lw_tint.a;
    float angle = atan(p.x, p.y);

    // Swollen by the bass and, a little more, by a kick.
    float swell = 1.0 + 0.030 * kick + 0.022 * bands.x;
    float lens = LENS * swell;
    float foot = FOOT * (1.0 + 0.020 * kick + 0.014 * bands.x);
    float px = 1.0 / unit;

    // --- its shadow, and the cover's light round it ------------------------
    vec4 drawn = vec4(0.0);
    float below = max(length(p + vec2(0.0, 26.0)) - lens, 0.0) / 86.0;
    drawn = over(drawn, vec3(0.0), mix(0.46, 0.32, light) * exp(-pow(below, 1.2)));

    // The colour of the side of the cover nearest, far out of focus.
    vec3 aura = mix(pal(0.30 + 0.25 * sin(angle + 0.6)), pal(0.62), smoothstep(200.0, 520.0, r));
    float far = r / (270.0 + 60.0 * bands.x + 30.0 * kick);
    float bright = exp(-far * far) * smoothstep(EDGE, 380.0, r) * (0.30 + 0.42 * bands.x + 0.40 * kick) * (0.35 + 1.5 * glow);
    drawn = over(drawn, aura * mix(1.0, 0.55, light), clamp(bright, 0.0, 0.75) * mix(0.80, 0.40, light));

    // --- the ring a kick sends out ----------------------------------------
    float out_ = foot + 20.0 + since * 620.0;
    float fine = exp(-pow((r - out_) / (2.2 + since * 16.0), 2.0)) * exp(-since * 4.2) * smoothstep(EDGE, 520.0, r);
    drawn = over(drawn, mix(pal(0.15), vec3(1.0), 0.35), fine * 0.55 * smoothstep(0.0, 0.03, since));

    // --- the bars ---------------------------------------------------------
    float step_ = 2.0 * PI / COUNT;
    float at = floor(angle / step_ + 0.5);
    if (r > lens - 4.0) {
        for (int k = -1; k <= 1; ++k) {
            float a = (at + float(k)) * step_;
            float w = abs(mod(a + PI, 2.0 * PI) - PI) / PI;
            vec2 level = levelAt(pow(w, 0.94));
            vec2 dir = vec2(sin(a), cos(a));
            vec2 q = vec2(dot(p, vec2(dir.y, -dir.x)), dot(p, dir));
            float half_ = 3.35;
            float tall = 7.0 + level.x * 142.0;
            vec3 colour = pal(w * 0.92);

            // A moment ago, left hanging as light.
            float then = max(tall, 7.0 + level.y * 156.0) + 10.0 * smoothstep(0.02, 0.2, level.y);
            float d2 = boxed(q - vec2(0.0, foot + then * 0.5), vec2(half_, then * 0.5), half_);
            float fade = smoothstep(then, tall * 0.7, q.y - foot);
            drawn = over(drawn, colour * 1.08, (0.12 + 0.34 * fade) * smoothstep(0.6 * px, -0.6 * px, d2));

            // And now.
            float d = boxed(q - vec2(0.0, foot + tall * 0.5), vec2(half_, tall * 0.5), half_);
            drawn = over(drawn, vec3(0.0), 0.16 * light * exp(-max(d, 0.0) / 3.5));
            float v = clamp((q.y - foot) / tall, 0.0, 1.0);
            vec3 b = mix(colour * 1.02, mix(colour, vec3(1.0, 0.93, 0.82), 0.50) * 1.22, pow(v, 1.7));
            b *= 0.86 + 0.24 * (1.0 - pow(abs(q.x) / half_, 2.0));
            b *= 0.92 + 0.25 * level.x;
            drawn = over(drawn, min(b, 1.0), smoothstep(0.6 * px, -0.6 * px, d));
        }
    }

    // --- the time gone by -------------------------------------------------
    float line = foot - 21.0;
    float ring = abs(r - line) - 1.4;
    float played = clamp(lw_scene.x, 0.0, 1.0);
    float round_ = mod(angle + 2.0 * PI, 2.0 * PI) / (2.0 * PI);
    float gone = played > 0.0005 ? smoothstep(0.0, 0.0015, played - round_) : 0.0;
    drawn = over(drawn, vec3(1.0), mix(0.24, 0.95, gone) * smoothstep(0.6 * px, -0.6 * px, ring));
    float turn = played * 2.0 * PI;
    float knob = length(p - line * vec2(sin(turn), cos(turn))) - (5.0 + 1.2 * kick);
    drawn = over(drawn, vec3(1.0), smoothstep(0.6 * px, -0.6 * px, knob) * step(0.0005, played));

    // --- the lens ---------------------------------------------------------
    float d = r - lens;
    if (d < 1.0) {
        float e = clamp(1.0 + d / 30.0, 0.0, 1.0);
        float rise = sqrt(max(1.0 - e * e, 0.0));
        vec2 dir = p / max(r, 1.0);
        vec3 glass;
        bool art = lw_options.x > 0.5 && iChannelResolution[3].x > 1.5;
        if (art) {
            vec2 uv = vec2(0.5) + p * mix(1.0, 0.93, e * e) / (2.0 * lens) * 0.94;
            vec2 apart = dir * e * e * (0.012 + 0.010 * kick);
            glass = vec3(coverAt(uv + apart).r, coverAt(uv).g, coverAt(uv - apart).b);
        } else {
            // No cover to show: the glass itself, in the four colours.
            float s = p.y / lens * 0.5 + 0.5;
            glass = pal(1.0 - s) * (0.35 + 0.45 * s) + pal(0.2) * 0.25 * exp(-dot(p + vec2(60.0, -70.0), p + vec2(60.0, -70.0)) / 9000.0);
        }
        vec3 normal = normalize(vec3(dir * e * e, 0.35 + rise));
        float rim = smoothstep(0.35, 1.0, e);
        glass += vec3(1.0) * pow(max(dot(normal, normalize(vec3(-0.45, 0.75, 0.6))), 0.0), 18.0) * 0.55 * rim;
        glass += vec3(1.0, 0.8, 0.7) * pow(max(dot(normal, normalize(vec3(0.5, -0.75, 0.45))), 0.0), 22.0) * 0.28 * rim;
        glass *= 1.0 - 0.18 * smoothstep(0.80, 1.0, e);
        drawn = over(drawn, min(glass, 1.0), smoothstep(0.7 * px, -0.7 * px, d));
    }

    fragColor = handed(drawn, fragCoord);
}
