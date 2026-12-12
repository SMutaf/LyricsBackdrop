// Retro TV: a late-night living room, lit only by an old television showing
// the song's cover.
//
// Written for this application. The idea -- a television showing what is
// playing -- is that of the Music TV wallpaper among Lively Wallpaper's own
// samples (rocksdanister/audio-visualizer-wallpaper, MIT), credited in
// THIRD_PARTY_NOTICES.md. How a tube's picture is made up -- a beam that
// widens as it brightens, the glow of light caught in the glass, the stripes
// of the mask -- follows what the libretro documentation for its CRT shaders
// describes; none of their code was used. The room, the set and how the
// music moves them are this file's own.
//
// The set stands on the taskbar. The room is dark and the set is its only
// lamp: its light, the colour of the picture, falls on the wall behind, the
// ledge under it and the dust hanging in the air, and flickers with the
// picture. A little blue from a window off to the left picks out the edges.
// On the set, a backlit meter's needle swings with how loud the song is, the
// slats of the speaker light up as the spectrum, and the knobs and the
// aerial catch the light. On the screen, the kick brightens the tube and tears a band of
// lines sideways, the snare splits the colours, and the hi-hat stirs the
// snow.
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

float vnoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

float box(vec2 p, vec2 half_, float r) {
    vec2 q = abs(p) - half_ + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

float segment(vec2 p, vec2 a, vec2 b) {
    vec2 pa = p - a;
    vec2 ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    return length(pa - ba * h);
}

// How much of a pixel a shape covers, from its distance, softened over
// about a pixel.
float fill(float d, float px) {
    return 1.0 - smoothstep(-px, px, d);
}

float luma(vec3 c) {
    return dot(c, vec3(0.3, 0.59, 0.11));
}

bool hasCover() {
    vec3 a = texture(iChannel3, vec2(0.5)).rgb + texture(iChannel3, vec2(0.25, 0.7)).rgb +
             texture(iChannel3, vec2(0.75, 0.3)).rgb;
    return dot(a, vec3(1.0)) > 0.01;
}

// What is being broadcast at a point of the picture, nought to one each way.
vec3 picture(vec2 uv, bool cover) {
    if (!cover) {
        // Nothing to show: the colour bars a station sent between programmes,
        // with the strip of reversed bars and the dark blocks under them.
        vec3 bars[7] = vec3[7](vec3(0.75), vec3(0.75, 0.75, 0.0), vec3(0.0, 0.75, 0.75),
                               vec3(0.0, 0.75, 0.0), vec3(0.75, 0.0, 0.75), vec3(0.75, 0.0, 0.0),
                               vec3(0.0, 0.0, 0.75));
        int bar = int(clamp(floor(uv.x * 7.0), 0.0, 6.0));
        if (uv.y > 0.33) {
            return bars[bar];
        }
        if (uv.y > 0.25) {
            return (bar % 2 == 0) ? bars[6 - bar] : vec3(0.04);
        }
        float block = floor(uv.x * 6.0);
        return block == 1.0 ? vec3(0.9) : (block == 3.0 ? vec3(0.12, 0.0, 0.3) : vec3(0.04));
    }
    // The cover is square and the screen is not: shown whole, from top to
    // bottom, with dark bands either side.
    vec2 at = vec2((uv.x - 0.5) * (4.0 / 3.0) + 0.5, uv.y);
    if (at.x < 0.0 || at.x > 1.0) {
        return vec3(0.015);
    }
    return texture(iChannel3, clamp(at, 0.0, 1.0)).rgb;
}

// The light coming off the tube at a point of its face: the picture drawn as
// lines of a beam, through the mask, with the snow and the glow of the glass.
// s runs from minus one to one across the face, already bulged.
vec3 tube(vec2 s, vec2 fragCoord, bool cover, float kick, float snare, float hat) {
    vec2 uv = s * 0.5 + 0.5;

    // A kick tears a band of lines sideways for a moment, the band drifting
    // slowly down the picture as a slipping hold does.
    float tear = exp(-pow((uv.y - fract(0.8 - iTime * 0.21)) * 9.0, 2.0));
    uv.x += 0.012 * kick * tear * sin(uv.y * 80.0 + iTime * 25.0);

    // The beam: one line at a time, each a soft stripe that is wider the
    // brighter it is, so bright parts of the picture fill in and dark parts
    // show the gaps between the lines.
    const float LINES = 190.0;
    float y = uv.y * LINES;
    float row = floor(y);
    float d = fract(y) - 0.5;
    float split = 0.0012 + 0.006 * snare;

    vec2 at = vec2(uv.x, (row + 0.5) / LINES);
    vec3 here;
    here.r = picture(at + vec2(split, 0.0), cover).r;
    here.g = picture(at, cover).g;
    here.b = picture(at - vec2(split, 0.0), cover).b;
    vec3 next = picture(vec2(uv.x, (row + 0.5 + sign(d)) / LINES), cover);

    float wHere = mix(0.2, 0.42, luma(here));
    float wNext = mix(0.2, 0.42, luma(next));
    float dNext = 1.0 - abs(d);
    vec3 beam = here * exp(-d * d / (2.0 * wHere * wHere)) +
                next * exp(-dNext * dNext / (2.0 * wNext * wNext));
    beam *= 1.45;

    // The light caught in the glass: a soft copy of the picture under it.
    vec3 caught = picture(uv + vec2(0.035, 0.0), cover) + picture(uv - vec2(0.035, 0.0), cover) +
                  picture(uv + vec2(0.0, 0.05), cover) + picture(uv - vec2(0.0, 0.05), cover);
    beam += caught * 0.045;

    // The stripes of the mask, a pixel each.
    float m = mod(fragCoord.x, 3.0);
    vec3 mask = vec3(m < 1.0 ? 1.0 : 0.72, (m >= 1.0 && m < 2.0) ? 1.0 : 0.72, m >= 2.0 ? 1.0 : 0.72);
    beam *= mask;

    // A little snow, stirred by the hi-hat.
    float snow = hash(floor(uv * vec2(300.0, LINES)) + vec2(fract(iTime * 7.31) * 91.0, 0.0));
    beam = mix(beam, vec3(snow * 0.8), 0.02 + 0.07 * hat);

    // Brighter on the kick, as the tube is driven harder.
    return beam * (1.0 + 0.25 * kick);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 res = iResolution.xy;
    vec2 p = (fragCoord - 0.5 * res) / res.y;
    float px = 1.0 / res.y;

    // The set stands on the taskbar: its feet on the line the taskbar's top
    // edge usually is, about one twenty-second of the screen up from the
    // bottom. The room is drawn round the set where it was designed, so it
    // is the room that is lowered.
    const float taskbarTop = -0.5 + 0.045;
    p.y -= taskbarTop - (-0.23);

    float kick = lw_drums.x;
    float snare = lw_drums.y;
    float hat = lw_drums.z;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) {
        kick = lw_drums.w;
        snare = 0.0;
        hat = 0.0;
    }
    float loud = clamp(band(0.002, 0.3) * 1.6, 0.0, 1.0);
    // Off when the layer says the cover is not to be shown: the bars then.
    bool cover = hasCover() && lw_options.x > 0.5;

    // --- where things are ---------------------------------------------------
    const vec2 tvAt = vec2(0.0, 0.02);
    const vec2 tvHalf = vec2(0.37, 0.25);
    const vec2 screenAt = vec2(-0.075, 0.03);
    const vec2 screenHalf = vec2(0.225, 0.17);

    // The colour and brightness of the picture as a whole: the lamp the room
    // is lit by.
    vec3 lamp = vec3(0.0);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            lamp += picture(vec2(0.2 + 0.3 * float(i), 0.2 + 0.3 * float(j)), cover);
        }
    }
    lamp /= 9.0;
    float flicker = 0.95 + 0.05 * sin(iTime * 61.0) * sin(iTime * 17.3);
    vec3 light = (lamp * (0.8 + 0.3 * loud) + 0.03) * (flicker + 0.4 * kick);

    // Moonlight, from a window off to the left: faint and blue.
    const vec3 moon = vec3(0.09, 0.12, 0.2);

    // --- the room -----------------------------------------------------------
    const float ledge = -0.23;   // where the set stands: the taskbar's top
    vec3 col;
    if (p.y > ledge) {
        // Plaster, with the faintest stripe of an old wallpaper.
        col = vec3(0.022, 0.022, 0.03);
        col *= 0.9 + 0.1 * vnoise(p * 140.0);
        col *= 0.95 + 0.05 * smoothstep(0.35, 0.65, abs(fract(p.x * 9.0) - 0.5) * 2.0);

        // The window's light lying across the wall, crossed by its frame.
        vec2 w = p - vec2(-0.7, 0.36);
        w.x -= w.y * 0.35;
        float pane = box(w, vec2(0.15, 0.26), 0.01);
        float bars = min(abs(w.x), abs(w.y - 0.02)) - 0.008;
        float shine = fill(pane, 0.02) * smoothstep(0.0, 0.012, bars);
        col += moon * 0.22 * shine * (0.8 + 0.2 * vnoise(p * 6.0 + iTime * 0.05));

        // The set's light on the wall behind it.
        col += light * 0.7 * exp(-length((p - screenAt) * vec2(0.75, 1.05)) * 2.8);

        // And a little darker just above the ledge, where the wall meets it.
        col *= 0.75 + 0.25 * smoothstep(0.0, 0.05, p.y - ledge);
    } else {
        // Under the set: a dark ledge, which on the desktop is the taskbar's
        // and in a preview is what the set is standing on, catching its
        // light in a pool right in front.
        float under = ledge - p.y;
        col = vec3(0.018, 0.015, 0.016);
        col += light * 0.3 * exp(-abs(p.x - screenAt.x) * 3.0) * exp(-under * 25.0);
        col += moon * 0.08 * exp(-under * 40.0);

        // The set's shadow, right under it.
        float contact = box(vec2(p.x - tvAt.x, p.y - ledge), vec2(tvHalf.x - 0.02, 0.01), 0.01);
        col *= 1.0 - 0.6 * fill(contact, 0.012);
    }

    // --- the aerial ---------------------------------------------------------
    vec2 aerial = vec2(tvAt.x + 0.08, tvAt.y + tvHalf.y);
    for (int i = 0; i < 2; ++i) {
        float side = i == 0 ? -1.0 : 1.0;
        float lean = side * (0.5 + 0.06 * float(i));
        vec2 tip = aerial + vec2(sin(lean), cos(lean)) * 0.19;
        float rod = segment(p, aerial, tip) - 0.0022;
        float ball = length(p - tip) - 0.0055;
        float metal = 0.5 + 0.5 * sin((p.y - aerial.y) * 40.0);
        vec3 chrome = vec3(0.05) + moon * 0.6 * metal + light * 0.35;
        col = mix(col, chrome, fill(min(rod, ball), px));
    }
    float base = length((p - aerial) * vec2(1.0, 1.6)) - 0.04;
    col = mix(col, vec3(0.03) + light * 0.12 + moon * 0.25 * smoothstep(-0.04, 0.0, p.x - aerial.x),
              fill(max(base, aerial.y - p.y), px));

    // --- the set --------------------------------------------------------------
    // Two short feet, then the cabinet.
    for (int i = 0; i < 2; ++i) {
        float side = i == 0 ? -1.0 : 1.0;
        float foot = box(p - vec2(side * 0.28, ledge + 0.008), vec2(0.03, 0.009), 0.004);
        col = mix(col, vec3(0.02), fill(foot, px));
    }

    float body = box(p - tvAt, tvHalf, 0.035);
    if (body < px * 2.0) {
        // Walnut veneer, the grain running along it.
        float g = vnoise(vec2(p.x * 3.0, p.y * 50.0));
        float grain = sin(p.y * 160.0 + g * 7.0 + vnoise(p * vec2(1.5, 6.0)) * 9.0);
        vec3 shell = mix(vec3(0.06, 0.03, 0.016), vec3(0.12, 0.065, 0.032), 0.5 + 0.5 * grain);
        shell *= 0.85 + 0.25 * vnoise(p * vec2(25.0, 220.0));

        // Lit a little by the room, a rim of moonlight along the top and the
        // left, and a varnished edge.
        float up = (p.y - tvAt.y) / tvHalf.y;
        shell *= 0.75 + 0.35 * smoothstep(-1.0, 1.0, up);
        float rim = 1.0 - smoothstep(0.0, 0.01, -body);
        shell += moon * 0.7 * rim * smoothstep(0.2, 1.0, up - 0.4 * (p.x - tvAt.x) / tvHalf.x);
        shell += vec3(0.05, 0.03, 0.02) * rim;
        col = mix(col, shell, fill(body, px));

        // The control panel: brushed metal down the right-hand side.
        const vec2 panelAt = vec2(0.255, 0.02);
        const vec2 panelHalf = vec2(0.075, 0.205);
        float panel = box(p - panelAt, panelHalf, 0.012);
        vec3 metal = vec3(0.07, 0.068, 0.065) * (0.85 + 0.15 * vnoise(vec2(p.x * 900.0, p.y * 8.0)));
        metal += light * 0.08 + moon * 0.15 * smoothstep(0.0, 0.2, p.y - panelAt.y);
        col = mix(col, metal, fill(panel, px));
        col = mix(col, vec3(0.015), fill(abs(panel) - 0.0015, px) * 0.6);

        // The meter, backlit amber, its needle swinging with the song.
        const vec2 meterAt = vec2(0.255, 0.165);
        float meterBox = box(p - meterAt, vec2(0.056, 0.03), 0.006);
        vec2 m = p - (meterAt - vec2(0.0, 0.04));
        float arc = abs(length(m) - 0.055) - 0.0008;
        float angleNow = atan(m.x, m.y);
        float ticks = step(0.93, fract(angleNow * 18.0 / PI)) * step(abs(length(m) - 0.058), 0.004);
        vec3 face = vec3(0.85, 0.55, 0.2) * (0.55 + 0.25 * exp(-length(m - vec2(0.0, 0.05)) * 20.0));
        face = mix(face, vec3(0.15, 0.06, 0.02), max(fill(arc, px), ticks) * step(abs(angleNow), 0.8));
        // Eased in, so a loud song sits the needle high on the scale and
        // the beat kicks it, rather than pinning it against the stop.
        float needleAt = 1.0 - exp(-1.5 * band(0.002, 0.3));
        float swing = mix(-0.7, 0.7, clamp(needleAt * 0.85 + 0.06 * kick, 0.0, 0.97));
        vec2 needleTip = vec2(sin(swing), cos(swing)) * 0.064;
        float needle = segment(m, vec2(0.0), needleTip) - 0.0007;
        face = mix(face, vec3(0.05, 0.02, 0.01), fill(needle, px) * step(0.025, m.y));
        col = mix(col, face, fill(meterBox, px));
        col = mix(col, vec3(0.02), fill(abs(meterBox) - 0.002, px));
        col += vec3(0.85, 0.55, 0.2) * 0.05 * exp(-max(meterBox, 0.0) * 60.0) * step(px, meterBox);

        // Two knobs: dark, with a bright ring of knurling and a mark.
        for (int i = 0; i < 2; ++i) {
            vec2 k = p - vec2(0.255, 0.075 - float(i) * 0.085);
            float d = length(k) - 0.03;
            float a = atan(k.y, k.x);
            vec3 knob = vec3(0.035) + moon * 0.35 * smoothstep(-0.03, 0.03, k.y - k.x * 0.5);
            knob += vec3(0.05) * step(0.5, fract(a * 24.0 / PI)) * smoothstep(0.022, 0.03, length(k));
            float mark = segment(k, vec2(0.0), vec2(cos(1.2 + float(i) * 2.1), sin(1.2 + float(i) * 2.1)) * 0.022) - 0.0015;
            knob = mix(knob, vec3(0.5), fill(mark, px));
            knob += light * 0.1;
            col = mix(col, knob, fill(d, px));
            col = mix(col, vec3(0.01), fill(abs(d) - 0.0012, px) * 0.7);
        }

        // The speaker: cloth behind its slats, and each slat a row of lights
        // that is the spectrum -- the low notes at the bottom -- running out
        // from the left as far as that part of the song is loud, green
        // going to amber and red.
        const vec2 speakerAt = vec2(0.255, -0.115);
        const vec2 speakerHalf = vec2(0.058, 0.06);
        float speaker = box(p - speakerAt, speakerHalf, 0.006);
        float cloth = 0.5 + 0.25 * sin(p.x * 1800.0) * sin(p.y * 1800.0);
        vec3 grille = vec3(0.022, 0.018, 0.016) * (0.8 + 0.4 * cloth);

        const float ROWS = 8.0;
        vec2 inside = (p - (speakerAt - speakerHalf)) / (speakerHalf * 2.0);
        float row = floor(inside.y * ROWS);
        float inRow = fract(inside.y * ROWS);
        // Each row against the others, so the lights show the shape of the
        // song rather than how loud it is: read as they come, a loud
        // song lit every row to the end and they stood still. The loudest
        // row reaches most of the way only when the song is loud, and the
        // high notes, quieter in any song, are lifted a little to match.
        float level = 0.0;
        if (speaker < px * 2.0) {
            float rows[8];
            float most = 0.0;
            float least = 1.0e3;
            for (int i = 0; i < 8; ++i) {
                float r = spectrum(pow((float(i) + 0.5) / ROWS, 1.6) * 0.3 + 0.004) *
                          (1.0 + 0.03 * float(i));
                rows[i] = r;
                most = max(most, r);
                least = min(least, r);
            }
            float reach = mix(0.45, 0.92, smoothstep(0.05, 0.6, most));
            // And spread between the quietest row and the loudest, since in
            // a loud song every band is loud and against the loudest alone
            // they were all nearly full.
            float r = rows[int(clamp(row, 0.0, ROWS - 1.0))];
            float spread = (r - least) / max(most - least, 0.04);
            level = mix(0.12, 1.0, spread) * reach * smoothstep(0.0, 0.08, most);
            level = clamp(level, 0.0, 1.0);
        }
        float slat = step(0.22, inRow) * step(inRow, 0.78);
        float cell = step(0.18, fract(inside.x * 10.0 - 0.05));
        // A lamp is on or off, never part of one.
        float on = step((floor(inside.x * 10.0) + 0.5) / 10.0, level) * cell;
        vec3 lamp_ = mix(vec3(0.2, 1.0, 0.4), vec3(1.0, 0.65, 0.15), smoothstep(0.45, 0.7, inside.x));
        lamp_ = mix(lamp_, vec3(1.0, 0.2, 0.12), smoothstep(0.78, 0.9, inside.x));
        vec3 slatColour = mix(vec3(0.05, 0.048, 0.045) + moon * 0.08, lamp_ * 0.95, on);
        grille = mix(grille, slatColour, slat);
        col = mix(col, grille, fill(speaker, px));
        // Their light on the panel round them.
        col += vec3(0.25, 0.8, 0.4) * 0.04 * loud * exp(-max(speaker, 0.0) * 80.0) * step(0.0, speaker);

        // The power light.
        vec2 led = p - vec2(0.305, -0.19);
        col = mix(col, vec3(1.0, 0.12, 0.05), fill(length(led) - 0.0045, px));
        col += vec3(1.0, 0.1, 0.04) * 0.04 * exp(-length(led) * 140.0);

        // --- the screen -----------------------------------------------------
        // A black surround, then the glass.
        float surround = box(p - screenAt, screenHalf + vec2(0.024), 0.05);
        vec3 bezel = vec3(0.012, 0.011, 0.012) + moon * 0.12 * smoothstep(0.0, 0.25, p.y - screenAt.y);
        col = mix(col, bezel, fill(surround, px));

        float glass = box(p - screenAt, screenHalf, 0.04);

        // The tube's light spilling over the surround and the cabinet.
        col += light * 0.35 * exp(-max(glass, 0.0) * 55.0) * step(0.0, glass);

        if (glass < px * 2.0) {
            vec2 s = (p - screenAt) / screenHalf;
            // The tube's bulge: the picture curls away into the corners.
            vec2 b = s * (1.0 + 0.07 * dot(s, s));
            vec3 face = vec3(0.0);
            float inside = step(max(abs(b.x), abs(b.y)), 1.0);
            if (inside > 0.0) {
                face = tube(b, fragCoord, cover, kick, snare, hat);
                // Dimmer and softer at the edges of the tube.
                face *= 1.0 - 0.6 * pow(clamp(length(b) * 0.72, 0.0, 1.0), 3.5);
                float corner = box(b, vec2(1.0), 0.18);
                face *= fill(corner, 0.03);
            }
            // The glass: dark grey where nothing is lit, with the room in it
            // -- a soft bright patch up and to the left, and a rim.
            face += vec3(0.012, 0.013, 0.016);
            float sheen = exp(-dot(s - vec2(-0.55, 0.6), (s - vec2(-0.55, 0.6)) * vec2(1.6, 4.0)) * 3.0);
            face += (moon * 0.5 + vec3(0.02)) * sheen;
            face += moon * 0.25 * smoothstep(-0.03, 0.0, glass) * smoothstep(0.0, 0.5, s.y - s.x * 0.3);
            col = mix(col, face, fill(glass, px));
        }
    }

    // --- dust in the light ------------------------------------------------------
    // Specks hanging in the air in front of the set, slowly drifting, seen
    // only where its light catches them.
    vec3 dust = vec3(0.0);
    for (int layer = 0; layer < 2; ++layer) {
        float scale = layer == 0 ? 26.0 : 41.0;
        vec2 q = p * scale + vec2(iTime * 0.09, iTime * (0.05 + 0.03 * float(layer))) + float(layer) * 17.0;
        vec2 cell = floor(q);
        float h = hash(cell);
        if (h > 0.86) {
            vec2 off = vec2(hash(cell + 3.1), hash(cell + 7.7)) - 0.5;
            off += 0.2 * vec2(sin(iTime * 0.7 + h * 40.0), cos(iTime * 0.5 + h * 30.0));
            float d = length(fract(q) - 0.5 - off * 0.6);
            float twinkle = 0.6 + 0.4 * sin(iTime * (1.0 + h * 2.0) + h * 60.0);
            dust += vec3(exp(-d * d * (layer == 0 ? 500.0 : 900.0)) * twinkle);
        }
    }
    float beam = exp(-length((p - screenAt) * vec2(0.6, 1.0)) * 3.2);
    col += dust * (light * 2.2 + moon * 0.2) * beam;

    // --- the camera ---------------------------------------------------------------
    // A gentle curve so the darks stay dark and the screen does not clip,
    // a vignette, and a little grain.
    col = col / (1.0 + col * 0.45);
    vec2 v = fragCoord / res - 0.5;
    col *= 1.0 - 0.85 * dot(v, v);
    col += (hash(fragCoord + fract(iTime) * 113.0) - 0.5) * 0.008;
    col = pow(max(col, vec3(0.0)), vec3(0.95));

    fragColor = vec4(col, 1.0);
}
