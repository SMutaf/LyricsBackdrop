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

const float PI = 3.14159265;

// How many bars round the whole ring, and how much of each slot is bar.
const float BARS = 120.0;
const float FILL = 0.55;

// How big the cover is, as a share of the screen's height, and how far the
// bars reach out past it at most.
const float COVER = 0.165;
const float REACH = 0.19;

// How far across the whole of it is at its default size, bars at their
// longest: what the size setting measures.
const float SPAN = 0.75;

float spectrum(float x) {
    return texture(iChannel0, vec2(x, 0.25)).x;
}

float wave(float x) {
    return texture(iChannel0, vec2(x, 0.75)).x;
}

// A bar's height, for a place round the ring from nought at the top to one
// at the bottom: the low notes take more of the ring than the high ones,
// as they are heard, and the top of the spectrum, which a song hardly
// fills, is left out.
float barHeight(float around) {
    float x = pow(around, 1.7) * 0.55 + 0.004;
    // A bar is the loudest of the few bins it stands for, so a narrow peak
    // is not lost between two bars.
    float v = max(spectrum(x), max(spectrum(x + 0.002), spectrum(x + 0.004)));
    // The treble is quieter: lifted, so the bottom of the ring moves too.
    v *= 1.0 + 0.9 * around;
    return clamp(v, 0.0, 1.0);
}

vec3 cover(vec2 uv) {
    return texture(iChannel3, uv).rgb;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 p = (fragCoord - 0.5 * iResolution.xy) / iResolution.y;

    // Where it has been put and how big, when it has: its middle that far
    // across and down the screen, and the whole of it, bars at their
    // longest, that share of the screen's height across.
    float scale = 1.0;
    if (lw_options.w > 0.0) {
        vec2 centre = vec2((lw_options.y - 0.5) * iResolution.x / iResolution.y, 0.5 - lw_options.z);
        scale = lw_options.w / SPAN;
        p = (p - centre) / scale;
    }
    // A pixel, in the equalizer's own measure, for its edges to stay sharp
    // however big it is drawn.
    float px = 1.0 / (iResolution.y * scale);

    float kick = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) kick = lw_drums.w;

    // The cover's own colour, roughly, for the bars and the background: a
    // handful of samples across it.
    vec3 tint = vec3(0.0);
    for (int i = 0; i < 9; i++) {
        vec2 at = vec2(float(i % 3), float(i / 3)) * 0.3 + 0.2;
        tint += cover(at);
    }
    tint /= 9.0;
    bool hasCover = dot(tint, vec3(1.0)) > 0.01;
    if (!hasCover) tint = vec3(0.35, 0.45, 0.9);

    // Brighter and more saturated, for light: the average of a cover is
    // usually a muddy middle.
    float grey = dot(tint, vec3(0.299, 0.587, 0.114));
    vec3 light = clamp(mix(vec3(grey), tint, 1.8) / max(grey, 0.15) * 0.75, 0.0, 1.0);
    vec3 lightTo = clamp(light.gbr * 0.6 + vec3(0.4), 0.0, 1.0);

    // A colour somebody chose, over the cover's.
    if (any(lessThan(lw_tint.rgb, vec3(0.99)))) {
        light = lw_tint.rgb;
        lightTo = clamp(mix(lw_tint.rgb, vec3(1.0), 0.45), 0.0, 1.0);
        tint = lw_tint.rgb * 0.6;
    }
    bool showArt = hasCover && lw_options.x > 0.5;

    // The background: dark, lit faintly from the middle in the cover's
    // colour.
    float r = length(p);
    vec3 colour = vec3(0.012, 0.014, 0.022) + tint * 0.22 * exp(-r * r * 4.0);

    // The cover breathes with the kick.
    float coverR = COVER * (1.0 + 0.035 * kick);

    // ---- The bars ------------------------------------------------------
    float angle = atan(p.x, p.y);
    float around = abs(angle) / PI;
    float slot = floor(around * BARS * 0.5);
    float centre = (slot + 0.5) / (BARS * 0.5);
    float height = barHeight(centre);

    // Where in its slot this point is, across: a bar is the middle of it.
    float across = fract(around * BARS * 0.5) - 0.5;
    float arc = abs(across) * (PI * 2.0 / BARS) * r;
    float halfWidth = FILL * 0.5 * (PI * 2.0 / BARS) * (coverR + 0.03);

    float inner = coverR + 0.018;
    float outer = inner + 0.006 + height * REACH;

    // Distance to the bar, a capsule from inner to outer along the ray.
    float along = clamp(r, inner, outer);
    float d = length(vec2(arc, r - along)) - halfWidth;
    float bar = smoothstep(1.5 * px, 0.0, d);
    float glow = exp(-max(d, 0.0) * 90.0 / (0.4 + 1.7 * lw_tint.a)) * lw_tint.a;

    vec3 barColour = mix(light, lightTo, smoothstep(inner, inner + REACH, r));
    barColour *= 0.75 + 0.5 * height;
    colour += barColour * (bar + glow * (0.4 + height));

    // ---- The waveform, a thin ring just inside the bars -----------------
    float wr = inner - 0.008 + (wave(around) - 0.5) * 0.02;
    float line = smoothstep(2.0 * px, 0.0, abs(r - wr) - 0.0008);
    colour += lightTo * line * 0.55;

    // ---- The cover -----------------------------------------------------
    if (r < coverR + 0.004) {
        vec2 uv = p / (coverR * 2.0) + 0.5;
        vec3 art = showArt ? cover(uv) : mix(vec3(0.08, 0.09, 0.13), light * 0.35, 0.5);
        float edge = smoothstep(coverR, coverR - 2.0 * px, r);
        // A ring of light round the rim.
        float rim = smoothstep(3.0 * px, 0.0, abs(r - coverR) - 0.002);
        colour = mix(colour, art, edge);
        colour += light * rim * (0.6 + 0.6 * kick);
    }

    // How much of the pixel is the equalizer, for a layer set to be
    // see-through: the disc whole, the bars and their glow by how bright
    // they are, the dark room round them not at all.
    float lit = max(colour.r, max(colour.g, colour.b));
    float covers = max(smoothstep(coverR + 0.004, coverR, r), clamp((lit - 0.03) * 2.5, 0.0, 1.0));
    fragColor = vec4(colour, covers);
}
