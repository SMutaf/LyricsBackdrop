// Orb, Glass: a ball of smoked glass that bends the wallpaper behind it, with
// the song as light folded up inside.
//
// Written for this application, GPL as the rest of it. The light is worked out
// in orb_glass_sim.glsl, which says how it answers the song; here it is put in
// the glass: what is behind seen through it upside down and split a little into
// its colours, the room mirrored on it, the bright rim, the shade it throws and
// the light that falls out of it on the desktop.

#define SONG_FROM iChannel0
#define SONG_ROW 0
#include "orb_song.glsl"
#include "orb_room.glsl"

const float BALL = 0.64;

// Where on the wallpaper a look through the ball ends up.
vec2 through(vec3 n, float bends) {
    vec3 in_ = refract(vec3(0.0, 0.0, -1.0), n, 1.0 / bends);
    vec3 far = n + in_ * 2.0 * dot(-n, in_);
    vec3 out_ = refract(in_, -far, bends);
    if (dot(out_, out_) < 0.01) out_ = reflect(in_, -far);
    return far.xy + out_.xy / max(-out_.z, 0.22) * 1.30;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 p = (2.0 * fragCoord - iResolution.xy) / iResolution.y;
    vec4 state = songTexel(0, 0);
    vec4 more = songTexel(2, 0);
    vec4 loud = songTexel(3, 0);
    float swell = state.y;
    float kick = state.z;
    float dark = 1.0 - lw_scene.z;

    float ball = BALL * (1.0 + 0.012 * swell + 0.040 * kick);
    vec2 b = p / ball;
    float r = length(b);
    float pixel = 2.0 / (iResolution.y * ball);
    float here = smoothstep(pixel, -pixel, r - 1.0);

    // Nothing reaches the edge of the square, where it would be cut off.
    float room = 1.0 - smoothstep(0.56, 1.0, length(p));

    // On the desktop: a soft shade under it, and its own light, the bass on
    // the left of it and the treble on the right. A kick runs out through it.
    vec3 wall = wallAt(p, 0.0);
    vec3 seen = wall;
    if (here < 1.0) {
        float off = max(r - 1.0, 0.0);
        float under = exp(-pow(max(length(b + vec2(0.0, 0.115)) - 1.0, 0.0) * 4.6, 1.25));
        seen *= 1.0 - mix(0.34, 0.28, dark) * under * room;

        vec3 left = mix(vec3(0.10, 0.50, 1.00), vec3(0.42, 0.26, 1.00), 0.35);
        vec3 right = mix(vec3(1.00, 0.20, 0.52), vec3(0.50, 0.26, 1.00), 0.35);
        float side = smoothstep(-1.3, 1.3, b.x * 0.8 - b.y * 0.7);
        vec3 spills = left * (1.0 - side) * (0.04 + 0.26 * loud.x)
                    + right * side * (0.04 + 0.30 * max(loud.y, loud.z));
        float ring = (off - state.w * 1.5) / 0.055;
        vec3 light = spills * exp(-pow(off * 2.6, 1.1)) * (0.55 + 0.5 * swell + 0.7 * kick)
                     + mix(left, right, side) * exp(-ring * ring) * exp(-state.w * 5.0) * 0.11;
        seen = lit(seen, light * room * room * mix(0.45, 1.0, dark));
    }

    vec3 orb = vec3(0.0);
    if (here > 0.0) {
        vec2 q = b * min(1.0, 0.9995 / max(r, 1e-4));
        vec3 n = vec3(q, sqrt(max(1.0 - dot(q, q), 0.0)));

        // The wallpaper through it, each colour bent a little differently, in
        // glass that is smoked the deeper the more of it there is.
        vec3 behind = vec3(wallAt(through(n, 1.40) * ball, 0.0).r,
                           wallAt(through(n, 1.43) * ball, 0.0).g,
                           wallAt(through(n, 1.47) * ball, 0.0).b);
        orb = behind * mix(vec3(0.60, 0.66, 0.80), vec3(0.13, 0.15, 0.24), pow(n.z, 0.8));

        vec3 inside = textureLod(iChannel0, fragCoord / iResolution.xy, 0.0).rgb;
        orb = lit(orb, inside);

        float grazing = 0.03 + 0.97 * pow(1.0 - n.z, 5.0);
        vec3 way = reflect(vec3(0.0, 0.0, -1.0), n);
        orb = mix(orb, roomAt(way), grazing * 0.85);
        orb += lampsAt(way) * (0.16 + 0.75 * grazing);
        // The far side of the ball catches the window too, upside down.
        orb += lampsAt(reflect(vec3(0.0, 0.0, -1.0), normalize(vec3(-n.xy * 0.92, n.z)))) * 0.05;

        // The rim, darker where the glass turns away and bright at the very
        // edge, brighter for a snare.
        orb *= 1.0 - 0.35 * smoothstep(0.86, 0.985, r) * smoothstep(1.0, 0.985, r);
        float upper = smoothstep(-0.2, 1.0, dot(b / max(r, 1e-4), vec2(-0.507, 0.862)));
        orb = lit(orb, vec3(0.90, 0.96, 1.0) * pow(smoothstep(0.90, 1.0, r), 3.0)
                           * (0.10 + 0.42 * upper + 0.30 * more.w));
    }

    fragColor = laidOver(mix(seen, orb, here), wall, here, fragCoord);
}
