// Milkdrop Flow: the picture. What Buffer A (flow_sim.glsl) has drawn,
// brought into the screen's range so that the brightest of it glows rather
// than clips, a little darker towards the corners.
//
// Written for this application; see flow_sim.glsl for where the idea comes
// from.
//
// iChannel0 is Buffer A; iChannel1 the sound.

float flowHash(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;
    vec3 c = texture(iChannel0, uv).rgb;

    // Bright, but never past white: the trail keeps its colour as it piles
    // up rather than going flat.
    c = 1.0 - exp(-c * 1.1);

    vec2 v = uv - 0.5;
    c *= 1.0 - 0.45 * dot(v, v) * 1.8;

    // Drawn see-through, the dark between the trails is the wallpaper's:
    // coverage from how bright it is. Dithered, so the fading tails do not
    // band.
    float n = flowHash(fragCoord) + flowHash(fragCoord + 17.31) - 1.0;
    float lum = dot(c, vec3(0.2126, 0.7152, 0.0722));
    float a = clamp(smoothstep(0.06, 0.5, lum) * 0.92 + n * 3.0 / 255.0, 0.0, 1.0);
    c += n / 255.0;
    fragColor = vec4(lw_seeThrough > 0.5 ? clamp(c / max(a, 0.02), 0.0, 1.0) : c,
                     lw_seeThrough > 0.5 ? a : 1.0);
}
