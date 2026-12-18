// Orb: Halo
//
// Written for this application, GPL as the rest of it. The look is that of
// the assistant rings: a sphere drawn only by the light round its edge,
// three thin rings of colour a little apart, so that where they part they
// split like light through a prism. No code from any of them.
//
// The rings bend and flow with the music (see auraRings): the bass bends
// them in two big lobes, the mids in three, the highs ripple them, and the
// louder it is the faster they run round. A kick brightens and thickens
// them, the bass lights a core inside. Quiet, they drift slowly, nearly
// round.
//
// iChannel0 is Buffer A (orb_sim.glsl), iChannel1 the sound; lw_drums is kick, snare, hi-hat and beat. Its
// coverage is its alpha.

const float PI = 3.14159265;

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

// What the music has been doing, from Buffer A (orb_sim.glsl), which is
// iChannel0 here; the sound itself is iChannel1. Each band of the spectrum
// as far as it pushes the wave out, measured against that band's own
// recent range and followed fast up and slowly down, the way the strings
// of Three lines hear a song.
const int ORB_BANDS = 32;

float bandPush(int i) {
    return texelFetch(iChannel0, ivec2(clamp(i, 0, ORB_BANDS - 1), 0), 0).x;
}

float pushAt(float s) {
    float x = clamp(s, 0.0, 1.0) * float(ORB_BANDS - 1);
    int i = int(floor(x));
    return mix(bandPush(i), bandPush(i + 1), smoothstep(0.0, 1.0, fract(x)));
}

vec4 orbState() {
    return texelFetch(iChannel0, ivec2(ORB_BANDS, 0), 0);
}

// The rings of light round the orb, drawn the way the liveliest voice
// orbs draw theirs (the Aura Field of voiceorbs, the iOS 9 Siri wave): a
// few rings, each a circle bent by a handful of long, low lobes -- two,
// three, five and eight round -- whose sizes drift on noise all the time,
// so no two moments are the same shape. The music decides how far each is
// bent: the bass the two big lobes, the mids the three, the highs the
// small ripples. Each ring runs on its own clock, and the clock runs with
// the song -- faster while it is loud, a surge on every kick -- so the
// rings flow with the music rather than wobbling in place. Each line is a
// gaussian with a softer bloom round it and a white-hot core, its colour
// turning along it, with a light sweeping round.
float noise(vec2 p);  // further down

float gKick;
float gClock;
float gLoud;
float gLowBands;
float gMidBands;
float gHighBands;

float bandsAverage(int from, int count) {
    float sum = 0.0;
    for (int i = 0; i < 12; i++) {
        if (i < count) sum += bandPush(from + i);
    }
    return sum / float(count);
}

void readMusic() {
    vec4 orb = orbState();
    gClock = orb.x + texelFetch(iChannel0, ivec2(ORB_BANDS + 1, 0), 0).x;
    gLoud = orb.z;
    gLowBands = bandsAverage(0, 8);
    gMidBands = bandsAverage(8, 12);
    gHighBands = bandsAverage(20, 12);
}

vec3 auraRing(vec2 p, float r, float radius, float thick, int index, vec3 from, vec3 to) {
    float fi = float(index);
    float a = atan(p.y, p.x);
    float ph = gClock * (1.0 + 0.35 * fi) + fi * 2.1;

    float amp1 = 0.6 + 0.8 * noise(vec2(ph * 0.35, fi * 7.3));
    float amp2 = 0.4 + 0.8 * noise(vec2(fi * 3.9, ph * 0.28 + 4.0));
    float amp3 = 0.4 + 0.8 * noise(vec2(ph * 0.5 + 9.0, fi * 2.7));
    float n = (0.10 + 0.9 * gLowBands) * amp1 * sin(2.0 * a + ph * 0.9)
            + (0.07 + 0.8 * gMidBands) * amp2 * sin(3.0 * a - ph * 1.3 + fi * 2.0)
            + (0.04 + 0.6 * gHighBands) * amp3 * sin(5.0 * a + ph * 1.7 + fi)
            + 0.3 * gHighBands * sin(8.0 * a - ph * 2.3 + fi * 1.3);
    n *= 0.5;

    float warp = 0.05 + 0.075 * gLoud + 0.03 * gKick;
    float rr = radius * (1.0 + n * warp * 2.2) + (fi - 1.0) * thick * 0.9;
    float d = abs(r - rr);
    float w = thick * (0.8 + 0.6 * abs(n)) * (1.0 + 0.4 * gKick);
    float band = exp(-(d * d) / (w * w));
    float bloom = exp(-d / (w * 2.6));

    float hue = smoothstep(0.1, 0.9, 0.5 + 0.5 * sin(a + gClock * 0.3 + fi * 1.4 + n * 3.0));
    vec3 c = mix(from, to, hue);
    float sweep = gClock * 0.8 + fi * 2.0;
    float shimmer = pow(0.5 + 0.5 * cos(a - sweep), 6.0) * 0.6
                  + pow(0.5 + 0.5 * cos(a + sweep * 1.3 + 2.0), 10.0) * 0.5;
    float layer = index == 1 ? 1.0 : 0.55;

    vec3 col = c * (band + bloom * 0.28) * layer
               * (0.7 + 0.5 * gLoud + 0.4 * gKick + shimmer * (0.3 + 0.7 * gLoud));
    col += mix(c, vec3(1.0), 0.45) * pow(band, 6.0) * 0.35 * layer;
    return col;
}

vec3 auraRings(vec2 p, float r, float radius, vec3 from, vec3 to) {
    float thick = radius * 0.022;
    return auraRing(p, r, radius, thick, 0, from, to)
         + auraRing(p, r, radius, thick, 1, from, to)
         + auraRing(p, r, radius, thick, 2, from, to);
}

// Light added over what is drawn, as premultiplied colour and coverage.
void addLight(inout vec3 rgb, inout float alpha, vec3 light) {
    light = 1.0 - exp(-light * 1.3);
    float lightAlpha = clamp(max(max(light.r, light.g), light.b), 0.0, 1.0);
    vec3 premul = rgb * alpha * (1.0 - lightAlpha) + light;
    alpha = alpha + lightAlpha * (1.0 - alpha);
    rgb = premul / max(alpha, 1e-4);
}

float band(float loHz, float hiHz) {
    float sum = 0.0;
    for (int i = 0; i < 6; i++) {
        float hz = mix(loHz, hiHz, (float(i) + 0.5) / 6.0);
        sum += texture(iChannel1, vec2(hz / 22050.0, 0.25)).r;
    }
    return sum / 6.0;
}

float lift(float v) {
    return smoothstep(0.32, 0.85, v);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash12(i), hash12(i + vec2(1.0, 0.0)), f.x),
               mix(hash12(i + vec2(0.0, 1.0)), hash12(i + vec2(1.0, 1.0)), f.x), f.y);
}

// The shape, the idea of the orb this one replaced: noise over the surface
// that the bass swells and the drums push out, so the sphere answers the
// song with its shape and not only with its light. Here it is the outline
// that moves -- noise read round a circle, so that it closes on itself, and
// drifting with time -- as a share of the radius at an angle.
float swellOf(float bass, float kick, float snare) {
    return clamp(1.3 * bass - 0.25 + 0.9 * kick + 0.5 * snare, 0.0, 1.2);
}

// Noise eased in its second change as well as its first, so the outline
// has no corners where the lattice meets.
float softNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return mix(mix(hash12(i), hash12(i + vec2(1.0, 0.0)), f.x),
               mix(hash12(i + vec2(0.0, 1.0)), hash12(i + vec2(1.0, 1.0)), f.x), f.y);
}

float shapeAt(float a, float t, float swell, float mid) {
    vec2 c = vec2(cos(a), sin(a));
    float n1 = softNoise(c * 1.5 + vec2(t * 0.9, -t * 0.6)) * 2.0 - 1.0;
    float n2 = softNoise(c * 2.8 + vec2(-t * 1.4, t * 1.0) + 7.3) * 2.0 - 1.0;
    // A crest stands out further than a trough sinks in.
    float lump = exp(1.3 * n1) - 1.0 + 0.3 * n2;
    return (0.008 + 0.045 * swell) * lump + 0.015 * mid * n2;
}

float gR;
float gEnergy;
float gSwell;
float gMid;

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 p = (2.0 * fragCoord - iResolution.xy) / iResolution.y;
    // Never exactly the middle, where an angle has no answer.
    if (dot(p, p) < 1e-8) p.x = 1e-4;
    float t = iTime;

    float bass = lift(band(40.0, 160.0));
    float mid = lift(band(250.0, 2000.0));
    float high = lift(band(3000.0, 9000.0));
    float kick = lw_drums.x;
    if (lw_drums.x + lw_drums.y + lw_drums.z <= 0.0) kick = lw_drums.w;
    vec4 orb = orbState();
    readMusic();
    kick = max(kick, orb.y);
    gSwell = swellOf(bass, kick, lw_drums.y);
    gMid = mid;
    gKick = kick;
    gEnergy = clamp(0.55 * bass + 0.35 * mid + 0.2 * high, 0.0, 1.0);
    gR = 0.42 * (1.0 + 0.01 * sin(t * 0.7));

    float r = length(p);

    vec3 light = auraRings(p, r, gR, vec3(0.2, 0.85, 1.0), vec3(1.0, 0.3, 0.75));

    // A core of light inside, lit by the bass.
    float rr = r / gR;
    light += vec3(0.45, 0.4, 1.0) * exp(-rr * rr * 3.0) * (0.04 + 0.30 * bass + 0.2 * kick);

    // Dark glass inside the rings, so they read on a light wallpaper too.
    float disc = (1.0 - smoothstep(gR * 0.92, gR * 1.0, r)) * 0.45;
    vec3 discColour = vec3(0.01, 0.01, 0.03);

    light = 1.0 - exp(-light * 1.3);
    float lightAlpha = clamp(max(max(light.r, light.g), light.b), 0.0, 1.0);
    vec3 premul = discColour * disc * (1.0 - lightAlpha) + light;
    float alpha = clamp(max(disc, lightAlpha), 0.0, 1.0);
    vec3 rgb = premul / max(alpha, 1e-4);

    // Nothing reaches the edge of its square, where it would be cut off.
    alpha *= smoothstep(1.0, 0.8, max(abs(p.x), abs(p.y)));

    float dither = hash12(fragCoord) + hash12(fragCoord + 17.31) - 1.0;
    rgb += dither / 255.0;
    alpha = clamp(alpha + dither * 2.0 / 255.0 * step(0.002, alpha), 0.0, 1.0);
    fragColor = vec4(rgb, alpha);
}
