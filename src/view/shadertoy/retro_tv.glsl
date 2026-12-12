// Retro TV: an old tube television in a dark room, showing the song's cover.
//
// Written for this application. The idea -- a television showing what is
// playing -- is that of the Music TV wallpaper among Lively Wallpaper's own
// samples (rocksdanister/audio-visualizer-wallpaper, MIT), credited in
// THIRD_PARTY_NOTICES.md. Its code was not used; the set, the screen and
// how the music moves it are this file's own.
//
// The screen bulges, as a tube's glass does, and shows the cover through
// scanlines and the red, green and blue stripes of its mask. A kick jolts
// the picture sideways and now and then rolls it; the snare splits its
// colours; how loud the song is decides how much snow there is. The panel
// at the side has a row of lights that are the spectrum. The screen's light
// falls on the wall and the floor and flickers with it.
//
// iChannel0 is the sound; iChannel3 the cover, black where there is none.

const float PI = 3.14159265;

float spectrum(float x) {
    return texture(iChannel0, vec2(x, 0.25)).x;
}

float band(float from, float to) {
    float sum = 0.0;
    for (int i = 0; i < 6; ++i) {
        sum += spectrum(mix(from, to, (float(i) + 0.5) / 6.0));
    }
    return sum / 6.0;
}

float hash(vec2 p) {
    p = fract(p * vec2(443.897, 441.423));
    p += dot(p, p.yx + 19.19);
    return fract((p.x + p.y) * p.x);
}

float box(vec2 p, vec2 half_, float r) {
    vec2 q = abs(p) - half_ + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

bool hasCover() {
    vec3 a = texture(iChannel3, vec2(0.5)).rgb + texture(iChannel3, vec2(0.25, 0.7)).rgb
             + texture(iChannel3, vec2(0.75, 0.3)).rgb;
    return dot(a, vec3(1.0)) > 0.01;
}

// What is on the screen at a point of the picture, nought to one each way.
vec3 picture(vec2 uv, bool cover) {
    if (!cover) {
        // No cover: the colour bars a set shows with nothing to show.
        float bar = floor(uv.x * 7.0);
        vec3 bars[7] = vec3[7](vec3(0.75), vec3(0.75, 0.75, 0.0), vec3(0.0, 0.75, 0.75), vec3(0.0, 0.75, 0.0),
                               vec3(0.75, 0.0, 0.75), vec3(0.75, 0.0, 0.0), vec3(0.0, 0.0, 0.75));
        return uv.y > 0.25 ? bars[int(clamp(bar, 0.0, 6.0))] : vec3(0.08 + 0.1 * step(0.5, fract(uv.x * 4.0)));
    }
    // The cover is square and the screen is not: shown whole, from top to
    // bottom, with its own edges drawn out dimly to the sides.
    float aspect = 4.0 / 3.0;
    vec2 at = vec2((uv.x - 0.5) * aspect + 0.5, uv.y);
    float outside = step(at.x, 0.0) + step(1.0, at.x);
    vec3 c = texture(iChannel3, clamp(at, 0.0, 1.0)).rgb;
    return outside > 0.0 ? c * 0.1 : c;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 res = iResolution.xy;
    vec2 p = (fragCoord - 0.5 * res) / res.y;

    float kick = lw_drums.x;
    float snare = lw_drums.y;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) {
        kick = lw_drums.w;
        snare = 0.0;
    }
    float loud = clamp(band(0.002, 0.3) * 1.6, 0.0, 1.0);
    // Off when the layer says the cover is not to be shown: the bars then.
    bool cover = hasCover() && lw_options.x > 0.5;

    // --- where things are ---------------------------------------------------
    const vec2 tvAt = vec2(0.0, 0.07);
    const vec2 tvHalf = vec2(0.47, 0.31);
    const vec2 screenAt = vec2(-0.085, 0.075);
    const vec2 screenHalf = vec2(0.3, 0.225);
    const float floorY = -0.3;

    // How bright the screen is, roughly, and its colour: what it throws
    // on the room.
    vec3 glow = (picture(vec2(0.3, 0.3), cover) + picture(vec2(0.7, 0.6), cover)
                 + picture(vec2(0.5, 0.5), cover)) / 3.0;
    glow = glow * (0.7 + 0.3 * loud) + 0.05;
    float flicker = 0.92 + 0.08 * sin(iTime * 47.0) * sin(iTime * 13.0) + 0.15 * kick;

    // --- the room ---------------------------------------------------------
    vec3 col;
    float toScreen = length((p - screenAt) * vec2(0.7, 1.0));
    if (p.y > floorY) {
        col = vec3(0.025, 0.022, 0.03) + glow * flicker * 0.5 * exp(-toScreen * 2.6);
    } else {
        float under = floorY - p.y;
        col = vec3(0.04, 0.032, 0.03) * (1.0 - under);
        // The screen's light on the floor, brightest just in front.
        col += glow * flicker * 0.45 * exp(-abs(p.x - screenAt.x) * 3.0) * exp(-under * 6.0);
    }

    // The set's shadow on the floor.
    float shadow = box(vec2(p.x - tvAt.x, (p.y - floorY) * 3.0), vec2(tvHalf.x * 1.05, 0.06), 0.05);
    col *= 1.0 - 0.6 * (1.0 - smoothstep(0.0, 0.08, shadow)) * step(p.y, floorY + 0.03);

    // --- the legs -----------------------------------------------------------
    for (int i = 0; i < 2; ++i) {
        float side = i == 0 ? -1.0 : 1.0;
        vec2 leg = p - vec2(tvAt.x + side * 0.34, floorY + 0.005);
        float d = box(leg - vec2(side * 0.012, 0.0), vec2(0.012, 0.03), 0.006);
        col = mix(col, vec3(0.05, 0.045, 0.05), 1.0 - smoothstep(0.0, 0.002, d));
    }

    // --- the set ------------------------------------------------------------
    float body = box(p - tvAt, tvHalf, 0.06);
    if (body < 0.002) {
        // Dark wood-brown plastic, lit from above and by its own screen.
        float up = (p.y - tvAt.y) / tvHalf.y;
        vec3 shell = mix(vec3(0.05, 0.035, 0.03), vec3(0.11, 0.075, 0.055), smoothstep(-1.0, 1.0, up));
        shell += glow * 0.06;
        // A bevel round its edge.
        shell += vec3(0.08) * (1.0 - smoothstep(0.0, 0.012, -body)) * smoothstep(-0.5, 1.0, up);
        shell *= 0.85 + 0.15 * smoothstep(0.0, 0.03, -body);
        col = mix(col, shell, 1.0 - smoothstep(0.0, 0.002, body));

        // The panel: two knobs, and a grille whose slots are the spectrum.
        vec2 panel = vec2(0.345, tvAt.y);
        for (int i = 0; i < 2; ++i) {
            vec2 k = p - (panel + vec2(0.0, 0.14 - float(i) * 0.12));
            float d = length(k) - 0.042;
            float a = atan(k.y, k.x);
            vec3 knob = vec3(0.13, 0.12, 0.12) * (0.75 + 0.25 * cos(a - 2.2));
            knob += vec3(0.25) * step(abs(sin(a * 0.5 + float(i) * 1.3)), 0.06) * step(length(k), 0.034);
            col = mix(col, knob, 1.0 - smoothstep(0.0, 0.002, d));
        }
        const int SLOTS = 9;
        for (int i = 0; i < SLOTS; ++i) {
            float y = tvAt.y - 0.06 - float(i) * 0.022;
            vec2 slot = p - vec2(panel.x, y);
            float d = box(slot, vec2(0.06, 0.006), 0.004);
            float level = spectrum(pow(float(SLOTS - i) / float(SLOTS), 1.6) * 0.3 + 0.004) * 1.4;
            float lit = smoothstep(0.0, 0.05, level * 0.06 - (slot.x + 0.06));
            vec3 slotColour = mix(vec3(0.015), mix(vec3(0.2, 1.0, 0.45), vec3(1.0, 0.35, 0.2), float(SLOTS - i) / 12.0), lit);
            col = mix(col, slotColour, 1.0 - smoothstep(0.0, 0.0015, d));
        }

        // --- the screen -------------------------------------------------------
        float bezel = box(p - screenAt, screenHalf + vec2(0.018), 0.055);
        col = mix(col, vec3(0.015, 0.013, 0.014), 1.0 - smoothstep(0.0, 0.002, bezel));

        float glass = box(p - screenAt, screenHalf, 0.045);
        if (glass < 0.002) {
            vec2 s = (p - screenAt) / screenHalf;
            // The tube's bulge.
            s *= 1.0 + 0.07 * dot(s, s);
            vec2 uv = s * 0.5 + 0.5;

            // A kick jolts the lines sideways, a strong one rolls the
            // picture; the snare splits the colours.
            uv.x += 0.012 * kick * sin(uv.y * 60.0 + iTime * 40.0);
            uv.y = fract(uv.y + pow(kick, 4.0) * 0.08);
            float split = 0.002 + 0.008 * snare;

            vec3 image;
            image.r = picture(uv + vec2(split, 0.0), cover).r;
            image.g = picture(uv, cover).g;
            image.b = picture(uv - vec2(split, 0.0), cover).b;

            // Snow, more of it the louder the song.
            float snow = hash(floor(uv * vec2(320.0, 240.0)) + fract(iTime * 13.7));
            image = mix(image, vec3(snow), 0.04 + 0.16 * loud * loud);

            // Scanlines, and the stripes of the mask.
            float line = 0.78 + 0.22 * sin(uv.y * 240.0 * PI);
            float mask = mod(fragCoord.x, 3.0);
            vec3 stripes = vec3(mask < 1.0 ? 1.0 : 0.82, mask >= 1.0 && mask < 2.0 ? 1.0 : 0.82, mask >= 2.0 ? 1.0 : 0.82);
            image *= line * stripes * flicker * 1.25;

            // Darker into the corners of the tube, and a soft reflection of
            // the room across the glass.
            image *= 1.0 - 0.55 * pow(length(s) * 0.72, 3.0);
            float shine = exp(-pow((s.x + s.y * 0.6 + 0.45) * 2.2, 2.0)) * 0.06;
            image += vec3(shine);

            float off = step(1.0, max(abs(s.x), abs(s.y)));
            image *= 1.0 - off;

            col = mix(col, image, 1.0 - smoothstep(0.0, 0.002, glass));
        }
    }

    vec2 v = fragCoord / res - 0.5;
    col *= 1.0 - 0.7 * dot(v, v);
    fragColor = vec4(col, 1.0);
}
