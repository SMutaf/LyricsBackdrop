// Orb, Metal: Buffer A. What the song is doing, and the drops the metal throws.
//
// Written for this application, GPL as the rest of it. Nothing here is a
// picture; it is numbers, in the corner of the buffer:
//
//   rows 0 to 8  the song: see orb_song.glsl
//   row 9        six drops:  x how far from the middle, in radii of the ball,
//                y how fast it goes out, z which way it lies, w how big it is
//
// A drop rests inside the ball, where it is not seen, on a spring. A kick
// throws three of them out of it and a snare one or two of the others: each
// draws a neck of metal after it, comes away, and is pulled back in.

#define SONG_FROM iChannel1
#define SONG_ROW 0
#include "orb_song.glsl"
#include "orb_song_sim.glsl"

vec3 hash31(float p) {
    vec3 q = fract(vec3(p) * vec3(0.1031, 0.1030, 0.0973));
    q += dot(q, q.yzx + 33.33);
    return fract((q.xxy + q.yzz) * q.zyx);
}

vec4 drop(int which, float dt, bool fresh) {
    float f = float(which);
    float at = f * 1.0472 + 0.5;
    if (fresh) return vec4(0.58, 0.0, at, 0.08);

    vec4 kept = texelFetch(iChannel1, ivec2(which, 9), 0);
    vec4 counts = songTexel(4, 0);
    float far = kept.x;
    float speed = kept.y;
    float way = kept.z;
    float size = kept.w;

    // Every other one at a time, and the next kick the rest.
    bool kicks = songKicks() && ((which + int(counts.x)) & 1) == 0;
    bool snares = songSnares() && (which + int(counts.y)) % 4 == 0;
    if (kicks || snares) {
        vec3 h = hash31(counts.x * 3.1 + counts.y * 7.7 + f * 13.7 + 1.0);
        // Only one that is home gets a new way to go and a new size.
        if (far < 0.80) {
            way = at + (h.x - 0.5) * 0.9 + 0.35 * sin(songClock() * 0.6);
            size = mix(0.055, 0.115, h.y * h.y);
        }
        speed += (kicks ? mix(5.6, 8.2, h.z) : 5.0) * (0.75 + 0.35 * songTexel(0, 0).y);
    }

    for (int i = 0; i < 4; ++i) {
        float t = dt / 4.0;
        speed += (34.0 * (0.58 - far) - 4.6 * speed) * t;
        far += speed * t;
    }
    if (far > 1.36) {
        far = 1.36;
        speed = min(speed, 0.0);
    }
    return vec4(max(far, 0.30), speed, way, size);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    float dt = songTime();
    bool fresh = songFresh();
    if (songStep(fragCoord, dt, fresh, fragColor)) return;

    ivec2 at = ivec2(fragCoord);
    fragColor = at.y == 9 && at.x < 6 ? drop(at.x, dt, fresh) : vec4(0.0);
}
