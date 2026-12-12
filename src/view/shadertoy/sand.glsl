// Cymatic sand: the picture. Reads the sand from Buffer A (sand_sim.glsl)
// and draws it as grains on a dark ringing plate.
//
// Written for this application; see sand_sim.glsl for where the idea
// comes from.
//
// iChannel0 is the sand, at a smaller size than the screen; iChannel1 the
// sound. The grains are drawn here, at the screen's own size, so they stay
// as fine as a pixel however small the sand was worked out at.

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float sandAt(vec2 uv) {
    // The two texels in the buffer's corner are the plate's state, not
    // sand: kept out of the picture.
    vec2 texel = uv * iChannelResolution[0].xy;
    if (texel.y < 1.5 && texel.x < 2.5) return 0.0;
    return texture(iChannel0, uv).r;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;
    vec2 centred = (fragCoord - 0.5 * iResolution.xy) / iResolution.y;

    float kick = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) kick = lw_drums.w;

    // The plate: dark brushed metal, lighter towards the middle.
    float vignette = smoothstep(1.25, 0.15, length(centred * vec2(0.85, 1.0)));
    float brushed = 0.008 * hash12(floor(fragCoord * vec2(0.08, 1.0)));
    vec3 plate = vec3(0.028, 0.032, 0.042) + vec3(0.045, 0.05, 0.065) * vignette + brushed;

    // How much sand is here, and how it slopes: a pile is lit on the side
    // facing the light and in shadow on the other.
    vec2 texel = 1.0 / iChannelResolution[0].xy;
    float sand = sandAt(uv);
    float right = sandAt(uv + vec2(texel.x, 0.0));
    float up = sandAt(uv + vec2(0.0, texel.y));
    vec2 slope = vec2(right - sand, up - sand);

    // Sand as grains: a pixel is a grain or bare plate, more often a grain
    // the more sand there is. The grains do not move from frame to frame;
    // the sand moves under them, which is what sand looks like.
    float cover = 1.0 - exp(-sand * 0.55);
    // Where the plate is shaking, grains are in the air: they jump to new
    // places every frame for as long as the hit lasts, so a kick is seen to
    // throw the sand off the crests and the lines stay still.
    float shaking = texture(iChannel0, uv).a * kick;
    float hop = step(0.15, shaking) * floor(float(iFrame) * 0.5);
    float grain = hash12(floor(fragCoord) + hop * 13.7);
    float isGrain = step(grain, cover);
    float shade = 0.65 + 0.35 * hash12(floor(fragCoord) + 17.0);

    // Where it is piled thick the grains run together into a ridge.
    float ridge = smoothstep(2.0, 7.0, sand);
    float lit = clamp(0.75 + dot(slope, vec2(-0.6, 0.8)) * 0.6, 0.35, 1.4);

    vec3 sandColour = vec3(0.93, 0.86, 0.72);
    vec3 grains = sandColour * shade * lit * (0.75 + 0.35 * ridge);

    // A kick lights the sand for a moment, most where it is thrown.
    grains *= 1.0 + 0.25 * kick + 0.6 * shaking;

    vec3 colour = mix(plate, grains, max(isGrain, ridge * 0.85));

    // A faint glow off the thickest lines, warm.
    colour += vec3(1.0, 0.8, 0.55) * 0.05 * smoothstep(3.0, 12.0, sand);

    fragColor = vec4(colour, 1.0);
}
