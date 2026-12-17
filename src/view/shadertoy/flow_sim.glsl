// Milkdrop Flow: the picture that flows. Buffer A of the Milkdrop Flow theme.
//
// Written for this application. The method is the one Ryan Geiss's
// MilkDrop made famous and Jordan Berg's Butterchurn (MIT) carries on in
// WebGL, credited in THIRD_PARTY_NOTICES.md: every frame the last frame is
// read back a little zoomed, turned and warped, a little darker and with
// its colours turned a little round the wheel, and the sound is drawn over
// it fresh. What was drawn a moment ago streams away from where it was
// drawn, and the music leaves a trail. No code or preset of either is here;
// the warp, the colours and the shapes are this file's own.
//
// The waveform is drawn as a ring round the middle, whose size swells with
// the bass and whose outline is the wave. A kick throws a brighter ring and
// pushes the flow faster; the snare turns the colours faster; the treble
// stirs the warp.
//
// Everything it does a frame -- the zoom, the turn, the fading, the colour
// turning -- is scaled by how long the frame was, so its trails last as
// long in seconds at 30 frames a second as at 60.
//
// iChannel0 is the sound; iChannel1 is this buffer as it was last frame;
// iChannel3 is the song's cover, whose colours the drawing takes when there
// is one.

const float PI = 3.14159265;

float spectrum(float x) {
    return texture(iChannel0, vec2(x, 0.25)).x;
}

float wave(float x) {
    return texture(iChannel0, vec2(x, 0.75)).x;
}

// How loud a stretch of the spectrum is, on average.
float band(float from, float to) {
    float sum = 0.0;
    for (int i = 0; i < 8; ++i) {
        sum += spectrum(mix(from, to, (float(i) + 0.5) / 8.0));
    }
    return sum / 8.0;
}

mat2 turn(float a) {
    float c = cos(a);
    float s = sin(a);
    return mat2(c, s, -s, c);
}

// A colour turned round the wheel by an angle, keeping its brightness.
vec3 hueTurn(vec3 c, float a) {
    const vec3 k = vec3(0.57735);
    float ca = cos(a);
    return c * ca + cross(k, c) * sin(a) + k * dot(k, c) * (1.0 - ca);
}

// A bright colour from a smooth wheel, for when there is no cover.
vec3 wheel(float t) {
    return 0.5 + 0.5 * cos(2.0 * PI * (t + vec3(0.0, 0.33, 0.67)));
}

// The cover's colours, roughly: a few samples across it, made bright.
vec3 coverColour(float t) {
    vec3 a = texture(iChannel3, vec2(0.3, 0.3)).rgb;
    vec3 b = texture(iChannel3, vec2(0.7, 0.4)).rgb;
    vec3 c = texture(iChannel3, vec2(0.5, 0.7)).rgb;
    vec3 d = texture(iChannel3, vec2(0.2, 0.8)).rgb;
    // Round the four and back to the first, smoothly.
    float w = fract(t) * 4.0;
    float f = smoothstep(0.0, 1.0, fract(w));
    vec3 col = w < 1.0 ? mix(a, b, f) : w < 2.0 ? mix(b, c, f) : w < 3.0 ? mix(c, d, f) : mix(d, a, f);
    float top = max(max(col.r, col.g), col.b);
    return top > 0.02 ? col / top : vec3(0.0);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 res = iResolution.xy;
    vec2 uv = fragCoord / res;
    vec2 aspect = vec2(res.x / res.y, 1.0);

    if (iFrame < 2) {
        fragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    // The row is linear in frequency, about 43 Hz a texel: 40-160 Hz,
    // 250 Hz-2 kHz and 2-8 kHz.
    float bass = band(40.0 / 22050.0, 160.0 / 22050.0);
    float mid = band(250.0 / 22050.0, 2000.0 / 22050.0);
    float treble = band(2000.0 / 22050.0, 8000.0 / 22050.0);

    // How many sixtieths of a second this frame stands for, so that what
    // happens every frame happens at the same pace in seconds at any frame
    // rate: at 30 a frame does twice what it does at 60.
    float steps = clamp(iTimeDelta * 60.0, 0.25, 4.0);

    float kick = lw_drums.x;
    float snare = lw_drums.y;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) {
        kick = lw_drums.w;
        snare = 0.0;
    }

    // --- the flow: where this texel's colour comes from -----------------
    //
    // Read from a little nearer the middle, so what is there grows outward;
    // turned slowly one way and then the other; and stirred by a field of
    // slow swirls the treble makes livelier.
    vec2 q = (uv - 0.5) * aspect;
    float zoom = pow(0.985 - 0.03 * bass - 0.025 * kick, steps);
    float angle = (0.005 * sin(iTime * 0.11) + 0.01 * (mid - 0.25) + 0.004 * sin(iTime * 0.37)) * steps;
    q = turn(angle) * q * zoom;
    float stir = (0.0025 + 0.006 * treble) * steps;
    q += stir * vec2(sin(q.y * 7.0 + iTime * 0.8), cos(q.x * 6.0 - iTime * 0.6));
    q += 0.0015 * vec2(sin(length(q) * 18.0 - iTime * 2.0), 0.0) * (0.5 + bass);
    vec2 from = q / aspect + 0.5;

    vec3 last = texture(iChannel1, from).rgb;

    // Darker each frame, so a trail fades in about a second, and its
    // colour turned a little round the wheel.
    last *= pow(0.935, steps);
    last = max(hueTurn(last, (0.006 + 0.05 * snare) * steps), 0.0);
    // And kept vivid: mixed together by the warp, colours drift to grey.
    float grey = dot(last, vec3(0.299, 0.587, 0.114));
    last = max(mix(vec3(grey), last, pow(1.06, steps)), 0.0);

    // --- what the sound draws over it, fresh ------------------------------
    vec2 p = (uv - 0.5) * aspect;
    float r = length(p);
    float a = atan(p.y, p.x);

    // Round the ring the wave runs out from the top and back on both sides,
    // so the ring closes on itself without a seam.
    float around = abs(a) / PI;
    float w = wave(around * 0.9 + 0.05) - 0.5;
    float ring = 0.13 + 0.12 * bass + 0.05 * kick + 0.16 * w;
    float pixel = 1.5 / res.y;
    float line = exp(-pow((r - ring) / (pixel * 1.6), 2.0));

    // A wider, fainter ring thrown out on a kick.
    float burst = exp(-pow((r - ring * 1.25) / (pixel * 5.0), 2.0)) * kick * kick;

    // Its colour: the cover's, round the ring and drifting in time, or a
    // wheel of colour where there is no cover.
    float t = iTime * 0.04 + around * 0.5;
    vec3 col = coverColour(t);
    if (dot(col, col) < 0.01) {
        col = wheel(t);
    } else {
        col = mix(col, wheel(t), 0.25);
    }

    vec3 drawn = col * (line * (0.3 + 0.7 * kick + 0.4 * bass) + burst * 0.4);

    // Sparks on the hi-hat: a few points flashing on the ring.
    float spark = smoothstep(0.985, 1.0, sin(a * 23.0 + iTime * 3.0)) * lw_drums.z;
    drawn += vec3(1.0) * spark * line * 1.5;

    fragColor = vec4(min(last + drawn, vec3(4.0)), 1.0);
}
