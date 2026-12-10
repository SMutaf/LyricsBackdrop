// Milkdrop Flow: the picture. What Buffer A (flow_sim.glsl) has drawn,
// brought into the screen's range so that the brightest of it glows rather
// than clips, a little darker towards the corners.
//
// Written for this application; see flow_sim.glsl for where the idea comes
// from.
//
// iChannel0 is Buffer A; iChannel1 the sound.

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;
    vec3 c = texture(iChannel0, uv).rgb;

    // Bright, but never past white: the trail keeps its colour as it piles
    // up rather than going flat.
    c = 1.0 - exp(-c * 1.1);

    vec2 v = uv - 0.5;
    c *= 1.0 - 0.45 * dot(v, v) * 1.8;

    fragColor = vec4(c, 1.0);
}
