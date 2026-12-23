// Orb, Metal: a ball of liquid metal with the desktop mirrored on it and a
// film of colours over it.
//
// Written for this application, GPL as the rest of it. The bass bulges it, the
// treble ripples it, a kick runs over it from the front to the back as a wave and
// throws out the drops that orb_metal_sim.glsl keeps. Its shape is a distance --
// how far any place is from it -- and a look is walked along that far at a time
// until it is there.

#define SONG_FROM iChannel0
#define SONG_ROW 0
#include "orb_song.glsl"
#include "orb_room.glsl"

const float BALL = 0.64;

vec4 gDrops[6];
float gClock;
float gBulge;
float gRipple;
float gWave;
float gStruck;
float gBody;

float joined(float a, float b, float over) {
    float h = max(over - abs(a - b), 0.0) / over;
    return min(a, b) - h * h * over * 0.25;
}

float metalAt(vec3 q) {
    float far = length(q);
    float slow = sin(q.x * 2.1 + gClock * 0.9) * sin(q.y * 2.4 - gClock * 0.72 + 1.0) * sin(q.z * 2.2 + gClock * 0.54 + 0.5);
    float quick = sin(q.x * 5.3 - gClock * 2.1 + q.y * 2.0) * sin(q.y * 4.7 + gClock * 1.7 + q.z * 2.0);
    // How far round the ball from its front, squared: a wave measured by the
    // distance itself would come to a point there.
    float from = 2.0 - 2.0 * q.z / max(far, 1e-3);
    float wave = (from - gWave * gWave) / (0.48 * max(gWave, 0.3));
    float body = far - gBody + gBulge * slow + gRipple * quick - gStruck * exp(-wave * wave);
    for (int i = 0; i < 6; ++i) {
        body = joined(body, length(q - gDrops[i].xyz) - gDrops[i].w, 0.20);
    }
    return body;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 p = (2.0 * fragCoord - iResolution.xy) / iResolution.y;
    vec4 state = songTexel(0, 0);
    vec4 more = songTexel(2, 0);
    vec4 loud = songTexel(3, 0);
    float swell = state.y;
    float kick = state.z;
    float dark = 1.0 - lw_scene.z;

    vec2 b = p / BALL;
    float r = length(b);
    float room = 1.0 - smoothstep(0.72, 1.0, length(p));

    vec3 wall = wallAt(p, 0.0);
    vec3 seen = wall;
    float under = exp(-pow(max(length(b + vec2(0.0, 0.13)) - 0.93, 0.0) * 4.0, 1.25));
    seen *= 1.0 - mix(0.40, 0.35, dark) * under * room;
    vec3 round_ = mix(vec3(0.45, 0.55, 1.0), vec3(1.0, 0.45, 0.75), smoothstep(-1.0, 1.0, b.x));
    float off = max(r - 0.92, 0.0);
    float ring = (off - state.w * 1.5) / 0.055;
    seen = lit(seen, round_ * room * room * mix(0.45, 1.0, dark)
                         * (exp(-pow(off * 3.0, 1.1)) * (0.03 + 0.07 * swell + 0.12 * kick)
                            + exp(-ring * ring) * exp(-state.w * 5.0) * 0.07));

    float here = 0.0;
    vec3 orb = vec3(0.0);
    if (r < 1.56) {
        gClock = songClock() * 0.95;
        gBody = 0.832 + 0.018 * swell + 0.120 * kick;
        gBulge = 0.030 + 0.085 * loud.x + 0.040 * loud.y;
        gRipple = 0.004 + 0.022 * loud.z + 0.032 * loud.w + 0.012 * more.w;
        gWave = state.w * 4.2;
        gStruck = 0.115 * exp(-state.w * 3.6) * smoothstep(0.0, 0.5, gWave);
        for (int i = 0; i < 6; ++i) {
            vec4 d = texelFetch(iChannel0, ivec2(i, 9), 0);
            gDrops[i] = vec4(cos(d.z) * d.x, sin(d.z) * d.x, 0.12 * sin(float(i) * 2.4), d.w);
        }

        // Walked from in front of it. A look that just misses is still partly
        // on it, by how much of its pixel is, which is what keeps the edge
        // smooth without drawing it four times over.
        float pixel = 2.0 / (iResolution.y * BALL);
        vec3 q = vec3(b, 1.10);
        vec3 nearest = q;
        float least = 10.0;
        for (int i = 0; i < 40; ++i) {
            float d = metalAt(q);
            if (d < least) {
                least = d;
                nearest = q;
            }
            if (d < 0.0015 || q.z < -0.9) break;
            q.z -= d * 0.74;
        }
        here = clamp(1.0 - (least - 0.0015) / pixel, 0.0, 1.0);
        // The last little way exactly, or the steps it stopped at would show
        // as rings in what is mirrored.
        for (int i = 0; i < 3 && least < 0.0015; ++i) nearest.z -= metalAt(nearest);

        if (here > 0.0) {
            vec2 e = vec2(1.0, -1.0) * 0.0022;
            vec3 n = normalize(e.xyy * metalAt(nearest + e.xyy) + e.yyx * metalAt(nearest + e.yyx)
                               + e.yxy * metalAt(nearest + e.yxy) + e.xxx * metalAt(nearest + e.xxx));
            n.z = max(n.z, 0.0);
            vec3 way = reflect(vec3(0.0, 0.0, -1.0), n);

            // The room on it: the desktop above, a dark floor below, and the
            // bright line where they meet.
            vec3 on = roomAt(way) * 1.05 + 0.05;
            float high = way.y + 0.10 * sin(way.x * 3.0);
            vec3 floor_ = wallAt(way.xy * vec2(2.70, 1.70), wallSoft()) * 0.30 + vec3(0.012, 0.014, 0.030);
            on = mix(on, floor_, smoothstep(0.10, -0.16, high));
            on += vec3(0.55, 0.62, 0.90) * 0.20 * smoothstep(-0.55, -1.0, high);
            on += 0.85 * exp(-pow((high - 0.10) / 0.055, 2.0)) * (0.4 + 0.6 * smoothstep(-1.0, 0.4, way.x));
            on += vec3(0.92, 0.96, 1.0) * smoothstep(0.50, 0.95, high) * 0.45;
            on += lampsAt(way) * 2.3;
            on *= 0.90 + 0.34 * kick + 0.16 * more.w;

            // The film's colours turn with the song and are the stronger for it.
            float turned = 1.0 - n.z;
            vec3 tint = 0.5 + 0.5 * cos(6.28318 * (turned * 0.95 + 0.10 * n.y + vec3(0.02, 0.30, 0.62) + songClock() * 0.045)
                                        + swell * 0.8 + kick * 0.9);
            on *= mix(vec3(1.0), tint * 1.45 + 0.12, 0.34 + 0.28 * turned + 0.18 * kick);
            on += tint * pow(turned, 3.0) * (0.36 + 0.30 * swell + 0.45 * kick);
            orb = on;
        }
    }

    fragColor = laidOver(mix(seen, orb, here), wall, here, fragCoord);
}
