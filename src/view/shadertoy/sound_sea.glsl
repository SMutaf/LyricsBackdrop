// Sound Sea: the picture. A sea of points running to the horizon, the nearest
// row the sound now and every row behind it a moment older.
//
// Written for this application, GPL as the rest of it. The points themselves
// are kept and moved in Buffer A (sound_sea_sim.glsl) and drawn as round dots;
// here they are coloured by how high each stands -- calm water pale, a slope
// the cover's own colour, a crest its light -- and given a little glow, over a
// deeper tone of evening so they have something to shine in.
//
// iChannel0 is the dots, .r how much dot and .g that much of how high, and .a
// and .b the same of the light round them;
// iChannel2 is Buffer A. lw_scene.z is how light the wallpaper is.

const int ACROSS = 192;
const int FIRST = 36000;

vec4 spare(int which) {
    int i = FIRST + which;
    return texelFetch(iChannel2, ivec2(i % ACROSS, i / ACROSS), 0);
}

vec3 coverColour(int which) {
    vec4 c = spare(67 + which);
    return vec3(c.x, c.y, c.w);
}

float hash21(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

// How high a point stands, as a colour: still water, a slope, a crest.
vec3 heightColour(float e, vec3 light, vec3 middle, vec3 deep, vec3 dark, float bright) {
    vec3 calm = mix(mix(vec3(0.42, 0.52, 0.62), deep, 0.25), vec3(1.0), bright * 0.75);
    vec3 stirred = mix(deep, vec3(1.0), 0.18 + 0.30 * bright);
    vec3 crest = mix(light, vec3(1.0, 0.95, 0.86), 0.45);
    e = clamp(e, 0.0, 1.0) * 4.0;
    vec3 c = mix(calm, stirred, smoothstep(0.0, 1.0, e));
    c = mix(c, middle, smoothstep(1.0, 2.0, e));
    c = mix(c, mix(middle, light, 0.55), smoothstep(2.0, 3.0, e));
    return mix(c, crest, smoothstep(3.0, 4.0, e));
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;
    float down = (1.0 - uv.y) * 1080.0;

    fragColor = vec4(0.0);
    if (down < 300.0) return;

    vec3 light = coverColour(0);
    vec3 middle = coverColour(1);
    vec3 deep = coverColour(2);
    vec3 dark = coverColour(3);
    vec4 state = spare(64);
    float bright = lw_seeThrough > 0.5 ? smoothstep(0.42, 0.72, lw_scene.z) : 0.0;
    float glow = lw_tint.a;

    // The evening under it.
    float far = clamp((down - 470.0) / 610.0, 0.0, 1.0);
    float cover = far < 0.42 ? mix(0.0, mix(0.55, 0.46, bright), smoothstep(0.0, 1.0, far / 0.42))
                             : mix(mix(0.55, 0.46, bright), mix(0.86, 0.80, bright), (far - 0.42) / 0.58);
    vec3 evening = mix(vec3(0.0010, 0.0024, 0.0045), mix(vec3(0.003, 0.012, 0.095), dark * 0.10, 0.45), bright);
    vec4 drawn = vec4(evening * cover, cover);

    // The light round them.
    vec4 seen = texelFetch(iChannel0, ivec2(uv * iChannelResolution[0].xy), 0);
    if (seen.a > 0.0005) {
        float e = seen.b / seen.a;
        float much = 1.0 - exp(-seen.a * (0.10 + 0.55 * glow) * (0.25 + 1.6 * e * e) * (1.0 + 0.6 * state.y));
        vec3 c = heightColour(e, light, middle, deep, dark, bright);
        drawn = vec4(drawn.rgb * (1.0 - much) + c * much, drawn.a + much * (1.0 - drawn.a));
    }

    vec2 dots = seen.rg;
    if (dots.x > 0.0005) {
        float e = dots.y / dots.x;
        float much = clamp(dots.x, 0.0, 0.98);
        vec3 c = heightColour(e, light, middle, deep, dark, bright);
        // Where dots lie over one another, in a crest seen from the side, it
        // is brighter still.
        c = mix(c, vec3(1.0, 0.97, 0.92), 0.35 * clamp((dots.x - 0.9) / 2.5, 0.0, 1.0));
        drawn = vec4(drawn.rgb * (1.0 - much) + c * much, drawn.a + much * (1.0 - drawn.a));
    }

    float n = hash21(fragCoord) + hash21(fragCoord + 17.31) - 1.0;
    float a = clamp(drawn.a + n * step(0.002, drawn.a) * 2.0 / 255.0, 0.0, 1.0);
    vec3 colour = drawn.a > 1e-3 ? drawn.rgb / drawn.a : vec3(0.0);
    vec3 shown = pow(clamp(colour, 0.0, 1.0), vec3(1.0 / 2.2)) + n / 255.0;

    // Not to be seen through: the same, laid on black here.
    fragColor = lw_seeThrough > 0.5 ? vec4(shown, a) : vec4(shown * a, 1.0);
}
