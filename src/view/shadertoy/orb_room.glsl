// What is round an orb: the wallpaper it hangs in front of, as light. Put into
// the looks that are seen through or mirror it where they say
// #include "orb_room.glsl".
//
// Written for this application, GPL as the rest of it. The wallpaper is
// iChannel2; lw_options has where the middle of the square the orb is drawn in
// is on the screen, and how tall that square is against it. Everything here is
// linear light.

float hash12(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

vec3 toLinear(vec3 c) {
    return c * c * (0.7 + 0.3 * c);
}

vec3 toScreen(vec3 c) {
    c = clamp(c, 0.0, 1.0);
    return clamp(1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, 0.0, 1.0);
}

// Light added to what is there, which it can fill but not overfill.
vec3 lit(vec3 base, vec3 light) {
    return 1.0 - (1.0 - clamp(base, 0.0, 1.0)) * exp(-max(light, 0.0));
}

// The wallpaper at a place in the square, whose middle is nought and whose
// edges are one, blurred over so many halvings of it.
vec3 wallAt(vec2 p, float blur) {
    if (iChannelResolution[2].x < 1.5) return vec3(0.010, 0.012, 0.020);
    float wide = iChannelResolution[2].x / iChannelResolution[2].y;
    float size = lw_options.w > 0.0 ? lw_options.w : 0.62;
    vec2 at = vec2(lw_options.y, 1.0 - lw_options.z) + p * 0.5 * size / vec2(wide, 1.0);
    return toLinear(textureLod(iChannel2, at, blur).rgb);
}

// How many halvings of the wallpaper blur it over a sixteenth of its height.
float wallSoft() {
    return max(log2(iChannelResolution[2].y / 16.0), 0.0);
}

// A tall window up and to the left, and a low lamp on the right: what every
// photograph of a glass ball has in it.
vec3 lampsAt(vec3 way) {
    const vec3 to = vec3(-0.5503, 0.6203, 0.5603);
    const vec3 along = vec3(0.7134, 0.0, 0.7007);
    const vec3 up = vec3(0.4346, 0.7853, -0.4425);
    float facing = dot(way, to);
    float window = 0.0;
    if (facing > 0.0) {
        vec2 w = vec2(dot(way, along), dot(way, up)) / max(facing, 0.001);
        vec2 q = abs(w) - vec2(0.33, 0.17);
        float edge = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - 0.07;
        window = smoothstep(0.02, -0.05, edge);
    }
    float lamp = pow(max(dot(way, vec3(0.8033, -0.4217, 0.4217)), 0.0), 26.0);
    return vec3(1.0, 0.985, 0.96) * window + vec3(0.80, 0.90, 1.0) * lamp * 0.22;
}

// The desktop as a room round the orb, soft, darker below.
vec3 roomAt(vec3 way) {
    return wallAt(way.xy * vec2(2.45, 1.30), wallSoft()) * (0.55 + 0.55 * smoothstep(-0.6, 0.9, way.y));
}

// A colour that is meant to be seen here, as one to be laid over whatever is:
// just as much of it as turns the wallpaper into that colour, so that anything
// else that lies between, a dimmed desktop or another layer, is still there
// under a shade or a light. All of it, where the orb is not seen through.
vec4 laidOver(vec3 wanted, vec3 wall, float solid, vec2 fragCoord) {
    vec3 to = toScreen(wanted);
    vec3 from = toScreen(wall);
    vec3 darker = 1.0 - to / max(from, 1e-3);
    vec3 lighter = (to - from) / max(1.0 - from, 1e-3);
    vec3 most = max(darker, lighter);
    float cover = clamp(max(most.r, max(most.g, most.b)), 0.0, 1.0);
    cover = mix(cover, 1.0, solid);
    vec3 colour = clamp((to - from * (1.0 - cover)) / max(cover, 1e-3), 0.0, 1.0);

    // Eight bits are too few for a glow as faint as these: the steps are
    // broken up with noise no brighter than one of them.
    float n = hash12(fragCoord) + hash12(fragCoord + 17.31) - 1.0;
    float seen = step(0.003, cover);
    return vec4(colour + n * seen / 255.0 / max(cover, 0.25), clamp(cover + n * seen * (1.0 - solid) / 255.0, 0.0, 1.0));
}
