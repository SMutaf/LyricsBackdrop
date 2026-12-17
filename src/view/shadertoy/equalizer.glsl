// Circular equalizer: the song's cover in a disc in the middle of the
// screen, and the spectrum standing round it in a ring of bars, the low
// notes at the top and the high ones meeting at the bottom, the same on
// both sides.
//
// Written for this application. The look -- a circular spectrum round the
// album cover -- is that of the Circular Equalizer wallpaper in Lively
// Wallpaper's catalogue, whose code was not seen; radial bars and a
// circle in the middle are also the Circular and Radial Bars modes of
// webprofusion's web-audio-viz (MIT), credited in THIRD_PARTY_NOTICES.md.
// No code from either.
//
// iChannel0 is the sound, a row of spectrum over a row of waveform;
// iChannel3 is the cover, black where there is none. lw_tint is the
// layer's colour -- white leaves the bars the cover's -- and in its alpha
// how much the bars glow; lw_options.x is nought when the cover is not to
// be shown, which leaves a dark disc in its place.
//
// The bars stand for 40 Hz to 12 kHz on a log axis, so each part of the
// ring is a stretch of octaves as it is heard, and a curve over each bar
// spreads the analyser's narrow window of loudness out, so loud and quiet
// bars differ in length rather than all standing at full. Their tips fade
// out. The cover's colour is kept to a light, gentle band -- never white,
// never neon -- and the rim does not flash with the kick. Its coverage is
// worked out part by part, the disc, the bars and their glow, under a soft
// shadow beneath the disc, so it sits on a light wallpaper as well as a
// dark one without painting a dark room round itself; and it is dithered.

const float PI = 3.14159265;

const float BARS = 96.0;
const float FILL = 0.42;

const float COVER = 0.165;
const float REACH = 0.17;
const float SPAN = 0.75;

float spectrum(float x) {
    return texture(iChannel0, vec2(x, 0.25)).x;
}

float wave(float x) {
    return texture(iChannel0, vec2(x, 0.75)).x;
}

// Nought at the top of the ring to one at the bottom: 40 Hz to 12 kHz on a
// log axis. The spectrum row is linear, about 43 Hz a texel.
float barHeight(float around) {
    float hz = 40.0 * pow(12000.0 / 40.0, around);
    float x = hz / 22050.0;
    float w = max(hz * 0.12, 43.0) / 22050.0;
    float v = max(spectrum(x), max(spectrum(x + w * 0.5), spectrum(x - w * 0.5)));
    // The treble is quieter; a gentle lift only.
    v *= 1.0 + 0.25 * around;
    // Expand the range: the analyser's dB window puts most music at 0.5..0.9.
    v = smoothstep(0.18, 0.92, v);
    return v;
}

vec3 cover(vec2 uv) {
    return texture(iChannel3, uv).rgb;
}

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * .1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 p = (fragCoord - 0.5 * iResolution.xy) / iResolution.y;

    float scale = 1.0;
    if (lw_options.w > 0.0) {
        vec2 centre = vec2((lw_options.y - 0.5) * iResolution.x / iResolution.y, 0.5 - lw_options.z);
        scale = lw_options.w / SPAN;
        p = (p - centre) / scale;
    }
    float px = 1.0 / (iResolution.y * scale);

    float kick = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) kick = lw_drums.w;

    // The cover's colour, roughly.
    vec3 tint = vec3(0.0);
    for (int i = 0; i < 9; i++) {
        vec2 at = vec2(float(i % 3), float(i / 3)) * 0.3 + 0.2;
        tint += cover(at);
    }
    tint /= 9.0;
    bool hasCover = dot(tint, vec3(1.0)) > 0.01;
    if (!hasCover) tint = vec3(0.35, 0.45, 0.9);

    // Keep the hue, set lightness and chroma into a narrow, pleasant band:
    // light enough to read, never white, never neon.
    float grey = dot(tint, vec3(0.299, 0.587, 0.114));
    vec3 chroma = tint - vec3(grey);
    float cLen = length(chroma);
    chroma = cLen > 1e-4 ? chroma / cLen * clamp(cLen * 1.6, 0.10, 0.28) : vec3(0.0);
    vec3 light = clamp(vec3(0.72) + chroma, 0.0, 1.0);
    vec3 lightTo = clamp(vec3(0.92) + chroma * 0.4, 0.0, 1.0);

    if (any(lessThan(lw_tint.rgb, vec3(0.99)))) {
        light = lw_tint.rgb;
        lightTo = clamp(mix(lw_tint.rgb, vec3(1.0), 0.45), 0.0, 1.0);
    }
    bool showArt = hasCover && lw_options.x > 0.5;

    float r = length(p);
    float coverR = COVER * (1.0 + 0.02 * kick);

    // ---- The bars ------------------------------------------------------
    float angle = atan(p.x, p.y);
    float around = abs(angle) / PI;
    float slot = floor(around * BARS * 0.5);
    float centre = (slot + 0.5) / (BARS * 0.5);
    float height = barHeight(centre);

    float across = fract(around * BARS * 0.5) - 0.5;
    float arc = abs(across) * (PI * 2.0 / BARS) * r;
    float halfWidth = FILL * 0.5 * (PI * 2.0 / BARS) * (coverR + 0.03);

    float inner = coverR + 0.022;
    float outer = inner + 0.004 + height * REACH;

    float along = clamp(r, inner, outer);
    float d = length(vec2(arc, r - along)) - halfWidth;
    float bar = smoothstep(1.5 * px, -0.5 * px, d);
    // Tips fade out, so the ring has no hard outer edge.
    float tipFade = 1.0 - 0.45 * smoothstep(inner, inner + REACH, r);
    float glowAmt = 0.35 * lw_tint.a + 0.12;
    float glow = exp(-max(d, 0.0) * 140.0) * glowAmt * (0.3 + 0.7 * height);

    vec3 barColour = mix(light, lightTo, smoothstep(inner, inner + REACH, r));
    float barA = bar * tipFade * (0.78 + 0.22 * height);
    float glowA = glow * (1.0 - bar);

    // ---- The waveform, a hairline just inside the bars -------------------
    float wr = inner - 0.010 + (wave(around) - 0.5) * 0.012;
    float line = smoothstep(1.5 * px, 0.0, abs(r - wr) - 0.0005) * 0.35;

    // ---- A soft shadow under the disc, for depth on any wallpaper ---------
    float shadow = (1.0 - smoothstep(coverR - 0.01, coverR + 0.05, length(p - vec2(0.0, -0.008)))) * 0.28;

    // ---- Compose: colour premultiplied, then hand back un-premultiplied --
    vec3 premul = vec3(0.0);
    float a = 0.0;
    // shadow (black)
    a = shadow;
    // glow and line (light)
    premul = premul * (1.0 - glowA) + barColour * glowA;
    a = a + glowA * (1.0 - a);
    premul = premul * (1.0 - line) + lightTo * line;
    a = a + line * (1.0 - a);
    // bars
    premul = premul * (1.0 - barA) + barColour * barA;
    a = a + barA * (1.0 - a);

    // ---- The cover -----------------------------------------------------
    float disc = smoothstep(coverR, coverR - 1.5 * px, r);
    if (disc > 0.0) {
        vec2 uv = p / (coverR * 2.0) + 0.5;
        vec3 art = showArt ? cover(uv) : mix(vec3(0.08, 0.09, 0.13), light * 0.35, 0.5);
        // A quiet inner vignette and a fixed hairline rim.
        art *= 1.0 - 0.18 * smoothstep(coverR * 0.6, coverR, r);
        float rim = smoothstep(1.5 * px, 0.0, abs(r - (coverR - 0.002)) - 0.0008) * 0.5;
        art = mix(art, lightTo, rim);
        premul = premul * (1.0 - disc) + art * disc;
        a = a + disc * (1.0 - a);
    }

    float n = hash12(fragCoord) + hash12(fragCoord + 17.31) - 1.0;
    a = clamp(a + n * 3.0 / 255.0, 0.0, 1.0);
    vec3 colour = a > 1e-3 ? premul / a : vec3(0.0);
    colour += n / 255.0;
    fragColor = vec4(clamp(colour, 0.0, 1.0), a);
}
