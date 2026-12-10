// Rings that breathe with the bass and shimmer with the top of the sound,
// over nothing. Meant to be added as light (blendMode "add"), where the
// black between the rings is no light at all.

float band(float from, float to) {
    // The average of the spectrum between two places along it.
    float sum = 0.0;
    for (int i = 0; i < 8; ++i) {
        float x = mix(from, to, (float(i) + 0.5) / 8.0);
        sum += texture(iChannel0, vec2(x, 0.25)).x;
    }
    return sum / 8.0;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 p = (fragCoord - 0.5 * iResolution.xy) / iResolution.y;

    float low = band(0.0, 0.03);
    float high = band(0.2, 0.5);

    float r = length(p);
    float a = atan(p.y, p.x);

    vec3 colour = vec3(0.0);
    for (int i = 0; i < 4; ++i) {
        float ring = 0.12 + float(i) * 0.09 + low * 0.08;
        float wobble = 0.006 * sin(a * float(5 + i * 2) + iTime * (1.0 + float(i) * 0.4)) *
                       (0.5 + 2.0 * high);
        float d = abs(r - ring - wobble);
        float glow = 0.0018 / (d * d + 0.0004) * 0.02;
        vec3 tint = 0.5 + 0.5 * cos(vec3(0.0, 2.1, 4.2) + float(i) * 0.9 + iTime * 0.2);
        colour += tint * glow * (0.4 + low);
    }

    fragColor = vec4(colour, 1.0);
}
