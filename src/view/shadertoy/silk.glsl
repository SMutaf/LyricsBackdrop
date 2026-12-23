// Silk: four ribbons of silk drawn across the desktop, moving as the song
// does.
//
// Written for this application, GPL as the rest of it. Each ribbon is a sheet
// of threads that turns over as it runs: where it is edge on the threads crowd
// together, which is where silk is brightest, and where it lies flat the
// wallpaper shows through it. They hang in front of the wall and throw a soft
// shadow on it.
//
// What it hears, from stage_sim.glsl: each ribbon has a part of the song --
// the bass, the low middle, the voice, the air -- and opens and brightens with
// it. The ribbons wave as widely as the song is loud against itself; a kick
// sends a swell running along them from left to right; and the voice and
// the air set the cloth trembling, in fine waves as tall as they are loud.
//
// iChannel0 is Buffer A. lw_options.z is where their
// middle is, down the screen, and .w how much of its height they take.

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

// One ribbon at a place: its colour, and how much of what is behind it hides.
// In .w of `shadow` nothing; in .x how far this place is into its shadow.
vec4 ribbon(vec2 p, float which, float amp, float middle, float heard, float swell, float bump, float shiver, out float shadow) {
    float x = p.x;
    float t = (kept(2, 0).x + kept(0, 0).x) * 0.34 + which * 3.7;
    float k = which;

    float wave = 0.62 * sin(x * 1.55 + t) + 0.30 * sin(x * 2.9 - t * 1.3 + k) + 0.12 * sin(x * 5.1 + t * 0.7);
    float slope = 0.62 * 1.55 * cos(x * 1.55 + t) + 0.30 * 2.9 * cos(x * 2.9 - t * 1.3 + k)
                  + 0.12 * 5.1 * cos(x * 5.1 + t * 0.7);
    float high = amp * (0.72 + 0.42 * swell);
    float centre = middle + high * wave + bump * 0.055 + shiver * (0.7 + 0.25 * k);

    // How it is turned: from one edge to the other, through edge on.
    float open = 0.62 + 0.62 * heard + 0.42 * bump;
    float turn = (0.175 * sin(x * (1.72 + 0.13 * k) + t * 0.8 + k * 2.75) + 0.055 * sin(x * 4.3 - t + k)) * open;
    float wide = sqrt(turn * turn + 0.00052);

    float off = p.y - centre;

    // Its shadow falls a little lower and to the right, and is soft.
    float under = abs(off + 0.050) - wide;
    shadow = smoothstep(0.050, -0.050, under);

    float v = off / wide;
    float px = sqrt(1.0 + high * high * slope * slope) * 1.1 / (iResolution.y * wide);
    float inside = smoothstep(1.0 + px, 1.0 - px, abs(v));
    if (inside <= 0.0) return vec4(0.0);

    float side = smoothstep(-0.045, 0.045, turn);
    float across = v * (side * 2.0 - 1.0);
    float dense = clamp(0.055 / wide, 0.0, 1.6);
    float fold = 0.5 + 0.5 * sin(across * 3.1 + x * 2.2 + k * 2.0 + sin(x * 3.0 + k) * 1.4 + t * 0.6);

    // The threads, until there are more of them than there are pixels.
    float along = v * 46.0;
    float each_ = 46.0 * px / 1.1;
    float thread = mix(0.5 + 0.5 * cos(along * 2.0 * PI), 0.5, smoothstep(0.22, 0.60, each_));

    float hue = clamp(0.10 + 0.34 * (1.0 - side) + 0.30 * fold + 0.08 * k + 0.10 * sin(x * 1.1), 0.0, 1.0);
    vec3 colour = pal(hue);
    float lit = 0.40 + 0.95 * pow(fold, 2.4) + 0.55 * dense + 0.26 * heard + 0.30 * bump;
    vec3 c = colour * lit;
    c += vec3(1.0, 0.90, 0.80) * pow(fold, 9.0) * (0.42 + 0.45 * heard);
    c += vec3(1.0, 0.86, 0.76) * smoothstep(0.90, 1.0, abs(v)) * (0.28 + 0.35 * heard);
    c *= 0.88 + 0.24 * thread;

    float cover = (0.44 + 0.30 * fold + 0.32 * dense + 0.08 * heard) * mix(0.80, 1.0, thread);
    cover *= smoothstep(0.0, 0.10, 1.04 - abs(v) * 0.96);
    return vec4(min(c, vec3(1.0)), clamp(cover, 0.0, 0.97) * inside);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    // Where the middle is and how much of the screen they take, in shares of
    // its height, up from the bottom.
    float size = lw_options.w > 0.0 ? lw_options.w / 0.55 : 1.0;
    float down = lw_options.w > 0.0 ? lw_options.z : 0.44;
    vec2 p = fragCoord / iResolution.y;
    p.y = (p.y - (1.0 - down)) / size;

    fragColor = vec4(0.0);
    if (abs(p.y) > 0.62) return;

    vec4 state = kept(0, 0);
    vec4 bands = kept(3, 0);
    float gap = kept(2, 0).y;
    float wide = iResolution.x / iResolution.y;
    float light = wallIsLight();

    // The swell a kick sends along, and the one before it on its way out.
    float strength = 0.45 + 0.55 * state.y;
    float first = (p.x - state.w * 2.1 + 0.05) / 0.17;
    float second = (p.x - (state.w + gap) * 2.1 + 0.05) / 0.17;
    float bump = strength * (exp(-first * first) + exp(-second * second)) * exp(-p.x * 0.30);

    // What the voice and the air of the song set trembling: two fine waves
    // running against each other, each as tall as its part is loud.
    float shiver = bands.z * bands.z * 0.0085 * sin(p.x * 17.0 - iTime * 7.0)
                   + bands.w * bands.w * 0.0050 * sin(p.x * 31.0 + iTime * 11.0)
                   + bands.y * 0.0060 * sin(p.x * 9.0 - iTime * 4.6);

    vec4 drawn = vec4(0.0);
    vec4 one[4];
    float shade = 0.0;
    for (int i = 0; i < 4; ++i) {
        float heard = i == 0 ? bands.x : i == 1 ? bands.y : i == 2 ? bands.z : bands.w;
        float shadow;
        one[i] = ribbon(p, float(i) * 1.6, 0.13 - 0.011 * float(i), 0.03 - 0.030 * float(i),
                        heard, state.y, bump, shiver, shadow);
        shade = max(shade, shadow * (i < 2 ? 1.0 : 0.6));
    }
    drawn = over(drawn, vec3(0.0), shade * mix(0.36, 0.26, light));
    for (int i = 0; i < 4; ++i) drawn = over(drawn, one[i].rgb * mix(0.88, 1.0, light), one[i].a);

    fragColor = handed(drawn, fragCoord);
}
