// Orb, Threads: Buffer A. The points the threads are strung through, and what
// they have heard.
//
// Written for this application, GPL as the rest of it. A ball wound of
// sixty-four threads, each a ring round it at a height of its own and each one
// bar of the spectrum, the bass at the foot and the treble at the top. A thread
// stands out from the ball where its bar is loud. It does so first in front, and
// what was heard goes from there round both sides to the back, so the ball is the
// last second and more of the song wrapped round itself: a note is a bulge that
// runs along one thread, a kick a ring that runs over them all.
//
// The buffer is 160 texels square, read as one long row:
//
//   0 to 20479: the points, three hundred and twenty to a thread
//     xy  where it is, a share of the picture across and up
//     z   half the thread's width in sixteenths of a pixel, a whole number, and
//         after the point how strong it is there: see shadertoy_strands.vert
//     w   which thread, nought at the foot to one at the top, for its colour
//   rows 128 to 136: the song, as orb_song.glsl keeps it, but for
//     texel 16 of row 128: x where in the memory below the present is
//   rows 137 to 158: forty-eight moments of every bar, a thirtieth of a second
//     apart, three bars to a row:  x how tall it was then

#define SONG_FROM iChannel1
#define SONG_ROW 128
#include "orb_song.glsl"
#include "orb_song_sim.glsl"

const int ACROSS = 160;
const int THREADS = 64;
const int ALONG = 320;
const int MOMENTS = 48;
const float A_SECOND = 30.0;
const float BALL = 0.57;

float presentWas() {
    return texelFetch(iChannel1, ivec2(16, SONG_ROW), 0).x;
}

float memory(int bar, int moment) {
    int m = (moment + MOMENTS * 2) % MOMENTS;
    return texelFetch(iChannel1, ivec2((bar % 3) * MOMENTS + m, SONG_ROW + 9 + bar / 3), 0).x;
}

// A bar as it was so many seconds ago.
float barThen(int bar, float ago, float present) {
    float now = songBar(bar).x;
    float back = ago * A_SECOND;

    // Four moments round it, weighed so that a line through them has no
    // corners. None is later than the present, which is the bar itself.
    float at = present - back;
    int m = int(floor(at));
    float f = at - floor(at);
    vec4 heard = vec4(memory(bar, m - 1), memory(bar, m), back < 1.0 ? now : memory(bar, m + 1),
                      back < 2.0 ? now : memory(bar, m + 2));
    float g = 1.0 - f;
    vec4 weights = vec4(g * g * g, 4.0 + f * f * (3.0 * f - 6.0), 4.0 + g * g * (3.0 * g - 6.0), f * f * f) / 6.0;
    return mix(now, dot(heard, weights), smoothstep(0.0, 2.0, back));
}

// A thread leans a little with the two beside it, so that they part and close
// as a sheaf does.
float heardOn(int thread, float ago, float present) {
    return 0.54 * barThen(thread, ago, present)
         + 0.23 * barThen(max(thread - 1, 0), ago, present)
         + 0.23 * barThen(min(thread + 1, THREADS - 1), ago, present);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    float dt = songTime();
    bool fresh = songFresh();
    if (songStep(fragCoord, dt, fresh, fragColor)) return;

    ivec2 at = ivec2(fragCoord);
    float before = fresh ? 0.0 : presentWas();
    float present = before + dt * A_SECOND;
    fragColor = vec4(0.0, 0.0, -1.0, 0.0);

    if (at.y >= SONG_ROW) {
        if (at.y == SONG_ROW && at.x == 16) {
            fragColor.x = present >= float(MOMENTS) ? present - float(MOMENTS) : present;
            return;
        }
        int row = at.y - SONG_ROW - 9;
        int bar = row * 3 + at.x / MOMENTS;
        if (row < 0 || at.x >= 3 * MOMENTS || bar >= THREADS) return;

        // Written where the present has just come to, and kept elsewhere.
        int moment = at.x % MOMENTS;
        int from = int(floor(before));
        int to = int(floor(present));
        bool now = false;
        for (int m = from + 1; m <= to; ++m) now = now || m % MOMENTS == moment;
        fragColor.x = fresh ? 0.0 : now ? songBar(bar).x : texelFetch(iChannel1, at, 0).x;
        return;
    }

    int which = at.y * ACROSS + at.x;
    int thread = which / ALONG;
    int along = which - thread * ALONG;
    vec4 state = songTexel(0, 0);
    float clock = songClock();

    float high = sin((float(thread) + 0.5) / float(THREADS) * 3.14159265 - 1.57079633);
    float wide = sqrt(max(1.0 - high * high, 0.0));
    float turn = float(along) / float(ALONG) * 6.2831853;

    // How far behind the front it is, nought to one at the back, and with it
    // how long ago what it shows was heard. Not the angle, which would leave a
    // crease down the middle where the two ways round part.
    float front = sin(turn);
    float round_ = 0.5 - 0.5 * front;

    // The unevenness of a thing wound by hand, always drifting.
    float drift = sin(turn * 2.0 + clock * 0.9 + high * 3.1) * 0.50
                + sin(turn * 3.0 - clock * 0.7 + high * 5.3) * 0.32
                + sin(turn * 7.0 + clock * 1.3 + high * 8.7) * 0.18;

    float heard = heardOn(thread, round_ * 1.05, before);
    float ring = (round_ - state.w * 1.55) / 0.13;
    float struck = 0.110 * exp(-ring * ring) * exp(-state.w * 1.9);
    // Loud, it stands out where it is loose, and stays by the ball where not.
    float loose = max(0.40 + 0.75 * drift, 0.0);
    float out_ = 0.008 + 0.020 * loose + pow(heard, 1.25) * (0.09 + 0.46 * loose * loose) + struck;
    // Little of it at the top and the foot, where the rings are small.
    out_ *= (1.0 - 0.42 * high * high) * smoothstep(0.0, 0.62, wide);
    float ball = BALL * (1.0 + 0.020 * state.y + 0.030 * state.z);

    // Tipped towards us and a little to one side, and swaying.
    float tip = 0.42 + 0.05 * sin(clock * 0.31);
    float lean = -0.26 + 0.07 * sin(clock * 0.23 + 1.0);
    vec3 q = (1.0 + out_) * vec3(wide * cos(turn), high, wide * front);
    q.yz = vec2(q.y * cos(tip) - q.z * sin(tip), q.y * sin(tip) + q.z * cos(tip));
    q.xy = vec2(q.x * cos(lean) - q.y * sin(lean), q.x * sin(lean) + q.y * cos(lean));

    float fine = iChannelResolution[2].y / 670.0;
    float loud = clamp(out_ * 3.0 - 0.06, 0.0, 1.0);
    float facing = smoothstep(-0.10, 0.10, q.z);
    float strength = mix(0.12 + 0.20 * loud, 0.40 + 0.34 * clamp(q.z * 1.2, 0.0, 1.0) + 0.42 * loud, facing);
    strength *= smoothstep(0.0, 0.22, wide);
    float radius = mix(0.56, 0.70 + 0.55 * loud, facing) * max(fine, 0.8);

    fragColor = vec4(0.5 + 0.5 * ball * q.x, 0.5 + 0.5 * ball * q.y,
                     floor(radius * 16.0 + 0.5) + clamp(strength, 0.02, 0.98),
                     (float(thread) + 0.5) / float(THREADS));
}
