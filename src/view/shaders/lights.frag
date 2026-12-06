#version 440

// A concert rig seen through haze, lit for this one pixel.
//
// Every head is a cone of light from a point just off the screen. What makes
// it read as a beam rather than a wedge of gradient is the smoke: light is
// only seen where there is something in the air to scatter it, so the cone
// is multiplied by a slow field of noise that drifts across the screen, and
// the beam comes and goes along its length the way a real one does through
// haze. Without that, the same numbers draw a set of torch shapes.
//
// Everything is added to what is already there, and the sum is held under a
// ceiling with a soft knee, so that the most light the rig can ever put on a
// pixel is the cap -- however many beams cross on it, and with the blinder
// on top.

layout(location = 0) in vec2 v_at;

layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;

    // How many heads, and how wide each shaft is in radians either side of
    // its aim.
    float beamCount;
    float beamWidth;

    // How much smoke there is, from none to a room you could not see across.
    float haze;

    // The item, in pixels; how far the smoke has drifted; and the blinder.
    vec2 size;
    float hazeTravelled;
    float flash;

    // The wash from below, as a colour and how much of it.
    vec4 wash;

    // The follow-spot: its middle and its two radii in pixels, then its
    // colour and how bright.
    vec4 spot;
    vec4 spotColour;

    // The brightest any pixel may be made.
    float cap;

    // Each head: where it hangs in pixels and which way it points, then its
    // colour and how brightly it burns.
    vec4 beamPlace[8];
    vec4 beamLight[8];
};

float hash(vec2 p) {
    p = fract(p * vec2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

// Value noise, smoothly interpolated. Cheap and soft, which is all smoke
// needs: it has no edges to get right.
float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);

    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));

    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

// A few octaves of it. Three for the big banks of smoke and two for the
// wisps in them: the eye cannot find a fourth through a beam, and every
// octave is paid for at every pixel of the screen.
float billows(vec2 p, int octaves) {
    float sum = 0.0;
    float weight = 0.5;
    float total = 0.0;

    for (int octave = 0; octave < 3; ++octave) {
        if (octave >= octaves) {
            break;
        }

        sum += weight * noise(p);
        total += weight;
        p = p * 2.07 + vec2(13.7, 7.3);
        weight *= 0.5;
    }

    return sum / total;
}

void main() {
    vec2 at = v_at;
    float tall = max(size.y, 1.0);

    // Measured against the height, so the smoke is the same size of smoke on
    // any shape of screen.
    vec2 uv = at / tall;

    // The smoke: two layers drifting different ways at different speeds,
    // which is what stops it reading as one picture sliding across. Pushed
    // apart in contrast so that there are clear pockets and thick banks
    // rather than an even grey.
    float drift = hazeTravelled;
    float slow = billows(uv * 2.2 + vec2(drift * 1.3, -drift * 0.35), 3);
    float fine = billows(uv * 6.5 + vec2(-drift * 2.1, drift * 0.6) + slow * 1.4, 2);

    float smoke = smoothstep(0.25, 0.8, 0.6 * slow + 0.4 * fine);

    // How much a beam is seen here. With no haze at all a beam is the cone
    // it is; with all of it the beam is mostly smoke, with gaps.
    float seen = mix(1.0, 0.05 + 1.8 * smoke * smoke + 0.4 * smoke, haze);

    vec3 light = vec3(0.0);

    // What the heads put into the room as a whole, for the smoke that is
    // lit by them without being in any one beam.
    vec3 room = vec3(0.0);

    int heads = int(beamCount + 0.5);
    float spread = tan(clamp(beamWidth, 0.005, 0.6));

    for (int head = 0; head < 8; ++head) {
        if (head >= heads) {
            break;
        }

        vec2 from = beamPlace[head].xy;
        vec2 way = beamPlace[head].zw;
        vec4 lit = beamLight[head];

        vec2 there = at - from;
        float along = dot(there, way);

        room += lit.rgb * lit.a;

        if (along <= 0.0 || lit.a <= 0.0) {
            continue;
        }

        float across = abs(there.x * way.y - there.y * way.x);

        // How far out from the middle of the cone this pixel is, as a share
        // of how wide the cone is this far down it. A little lens at the
        // top so the very start of the beam is not a point.
        float wideHere = along * spread + tall * 0.012;
        float out1 = across / wideHere;

        // Far enough out that nothing of this beam is left to see, which is
        // most of the screen for most of the beams.
        if (out1 > 3.5) {
            continue;
        }

        // A soft shaft with a brighter rod down the middle of it, which is
        // what a moving head looks like through smoke: not a flat wedge and
        // not a laser line, but a column of lit air that is densest at its
        // heart.
        float body = exp(-out1 * out1 * 1.3);
        float core = exp(-out1 * out1 * 9.0);

        // Fading with distance, and spreading its light over a wider cone
        // the further it goes. Long enough to cross the screen.
        float fall = 1.0 / (1.0 + 1.4 * along / tall);

        // The fixture's own glare where the beam leaves it.
        float glare = exp(-along / (tall * 0.06)) * 0.8;

        float strength = (body * 0.62 + core * 0.38) * fall * seen + glare * core;

        light += lit.rgb * lit.a * strength;
    }

    // The smoke between the beams, faintly lit by all of them at once. It
    // is what makes the room read as a room full of haze rather than a
    // black screen with light drawn on it. Very little of it, and more of
    // it up near the rig than down by the icons.
    float upper = 1.0 - 0.6 * clamp(at.y / tall, 0.0, 1.0);
    light += room / max(float(heads), 1.0) * haze * smoke * upper * 0.06;

    // The wash: a coloured glow up from the bottom of the screen and a
    // little in from the sides, lighting the smoke rather than the air, so
    // it too has billows in it.
    float across01 = at.x / max(size.x, 1.0);

    float floor1 = smoothstep(0.45, 1.05, at.y / tall);
    floor1 *= floor1;

    float sides = exp(-across01 * 9.0) + exp(-(1.0 - across01) * 9.0);
    sides *= smoothstep(0.25, 1.0, at.y / tall);

    float washed = (floor1 + 0.35 * sides) * (0.45 + 0.9 * smoke);
    light += wash.rgb * wash.a * washed * 0.55;

    // The follow-spot: a soft pool of light behind the words, with a little
    // of the smoke in it so it is not a flat disc.
    if (spotColour.a > 0.0) {
        vec2 off = (at - spot.xy) / max(spot.zw, vec2(1.0));
        float pool = exp(-dot(off, off) * 2.4);
        light += spotColour.rgb * spotColour.a * pool * (0.22 + 0.08 * smoke);
    }

    // The blinder, from the top of the screen down: brightest where the rig
    // is, which is where a blinder hangs.
    if (flash > 0.0) {
        float fromTop = 1.0 - clamp(at.y / tall, 0.0, 1.0);
        light += vec3(1.0, 0.95, 0.86) * flash * (0.35 + 0.65 * fromTop * fromTop);
    }

    // Held under the cap with a soft knee rather than clipped: light that
    // piles up on a pixel keeps getting brighter, ever more slowly, and
    // never reaches the cap.
    float ceiling = max(cap, 0.05);
    light = ceiling * (1.0 - exp(-light / ceiling));

    // A little noise of its own so a dark gradient does not band.
    light += (hash(at + fract(hazeTravelled) * 97.0) - 0.5) / 255.0;
    light = max(light, vec3(0.0));

    // Added rather than laid over. The scene graph blends premultiplied
    // colour as source plus destination times one-less-the-source-alpha, so
    // an alpha of nothing leaves the destination whole and adds the colour
    // to it: which is what light does.
    fragColor = vec4(light * qt_Opacity, 0.0);
}
