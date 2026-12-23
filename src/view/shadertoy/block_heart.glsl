// Block Heart: the pixel heart everybody knows, built of keys that stand out
// of the wall and play the song.
//
// Written for this application, GPL as the rest of it. Fifteen keys by
// thirteen, each a rounded block standing as high as the heart is thick
// there, coloured from the light of the cover at the top to its dark at the
// point, with the glint a pixel heart has on its left shoulder. They are lit
// from the upper left, shade one another, and throw a shadow on the wall.
//
// What it hears, from stage_sim.glsl, where the keys are moved: the middle of
// the heart has the bass and its edge the treble, so it works as a meter does;
// a kick is a beat of the heart -- all of it swells, twice, as a heart does --
// and runs out through the keys as a ring.
//
// How it is drawn: the ray of each pixel goes from one key's place to the
// next, and only the block that stands there is looked for, within the piece
// of the ray that crosses it. Looking for the nearest of all of them at every
// step, as a scene of shapes is usually drawn, is many times the work.
//
// iChannel0 is Buffer A. lw_options.y, z and w are where the heart is and how
// big.

vec4 kept(int x, int y) {
    return texelFetch(iChannel0, ivec2(x, y), 0);
}

vec4 barAt(int bar) {
    bar = clamp(bar, 0, 63);
    return kept(bar % 32, 1 + bar / 32);
}

// Four colours of the cover, light to dark, and everything between them.
vec3 pal(float t) {
    t = clamp(t, 0.0, 1.0) * 3.0;
    int i = int(min(floor(t), 2.0));
    return mix(kept(4 + i, 0).rgb, kept(5 + i, 0).rgb, smoothstep(0.0, 1.0, t - float(i)));
}

float hash21(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

// What is drawn so far, its colour already multiplied by how much of the
// wallpaper it covers; and one more thing laid over it.
vec4 over(vec4 under, vec3 colour, float cover) {
    return vec4(under.rgb * (1.0 - cover) + colour * cover, under.a + cover * (1.0 - under.a));
}

// How light the wallpaper is, for what has to be drawn otherwise over a light
// one: nought for a dark one, one for a light one, and nought where the theme
// is told not to let it through, which leaves it on black.
float wallIsLight() {
    return lw_seeThrough > 0.5 ? smoothstep(0.42, 0.72, lw_scene.z) : 0.0;
}

// Handed over: the colour alone, as the eye has it rather than as light adds,
// with how much it covers; dithered, so soft light does not band.
vec4 handed(vec4 drawn, vec2 pixel) {
    float n = hash21(pixel) + hash21(pixel + 17.31) - 1.0;
    float cover = clamp(drawn.a + n * step(0.002, drawn.a) * 2.0 / 255.0, 0.0, 1.0);
    vec3 colour = drawn.a > 1e-3 ? drawn.rgb / drawn.a : vec3(0.0);
    vec3 seen = pow(clamp(colour, 0.0, 1.0), vec3(1.0 / 2.2)) + n / 255.0;

    // Not to be seen through: the same, laid on black here.
    return lw_seeThrough > 0.5 ? vec4(seen, cover) : vec4(seen * cover, 1.0);
}

const float WHOLE = 0.47;
const float HALF_WIDTH = 0.455;
const float ROUNDED = 0.135;
const float BACK = -1.2;

// The key standing at a place: how far out it stands, below nought for none,
// and how much of that is the music's.
vec4 keyAt(vec2 at) {
    ivec2 t = ivec2(int(at.x) + 11, 13 - int(at.y));
    if (t.x < 0 || t.x > 22 || t.y < 3 || t.y > 23) return vec4(-1.0, 0.0, 0.0, 0.0);
    return kept(t.x, t.y);
}

vec2 placeOf(vec2 p) {
    return floor(p + 0.5);
}

float block(vec3 q, vec3 half_) {
    vec3 a = abs(q) - half_ + ROUNDED;
    return length(max(a, 0.0)) + min(max(a.x, max(a.y, a.z)), 0.0) - ROUNDED;
}

vec3 blockNormal(vec3 q, vec3 half_) {
    vec3 a = abs(q) - half_ + ROUNDED;
    vec3 m = max(a, 0.0);
    if (dot(m, m) < 1e-6) {
        m = a.z > a.x && a.z > a.y ? vec3(0.0, 0.0, 1.0) : a.x > a.y ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
    }
    return normalize(m * sign(q));
}

bool find(vec3 from, vec3 ray, out vec3 hit, out vec3 normal, out vec2 key, out vec4 found) {
    hit = vec3(0.0);
    normal = vec3(0.0, 0.0, 1.0);
    key = vec2(0.0);
    found = vec4(0.0);

    float t = (5.3 - from.z) / ray.z;
    float last = (BACK - from.z) / ray.z;
    vec2 at = placeOf((from + ray * t).xy);
    vec2 way = vec2(ray.x < 0.0 ? -1.0 : 1.0, ray.y < 0.0 ? -1.0 : 1.0);
    vec2 slope = vec2(abs(ray.x) < 1e-5 ? 1e-5 * way.x : ray.x, abs(ray.y) < 1e-5 ? 1e-5 * way.y : ray.y);

    for (int cell = 0; cell < 9; ++cell) {
        vec2 leaves = (at + way * 0.5 - from.xy) / slope;
        float end = min(min(leaves.x, leaves.y), last);
        vec4 k = keyAt(at);
        if (k.x > 0.0) {
            vec3 half_ = vec3(HALF_WIDTH, HALF_WIDTH, (k.x - BACK) * 0.5);
            vec3 middle = vec3(at, (k.x + BACK) * 0.5);
            float s = max(t, (k.x - from.z) / ray.z);
            float d = 1.0;
            for (int i = 0; i < 11; ++i) {
                if (s > end) break;
                d = block(from + ray * s - middle, half_);
                if (d < 0.004) break;
                s += d;
            }
            if (s <= end && d < 0.05) {
                hit = from + ray * s;
                normal = blockNormal(hit - middle, half_);
                key = at;
                found = k;
                return true;
            }
        }
        if (end >= last) break;
        t = end;
        if (leaves.x < leaves.y) at.x += way.x;
        else at.y += way.y;
    }
    return false;
}

vec3 lit(vec3 hit, vec3 normal, vec2 key, vec4 found, vec3 ray, float beat) {
    vec3 to = normalize(vec3(-0.52, 0.74, 0.62));
    float facing = max(dot(normal, to), 0.0);

    // Whether a taller key stands in its light.
    float sun = 1.0;
    if (facing > 0.0) {
        for (int i = 0; i < 10; ++i) {
            vec3 on = hit + normal * 0.03 + to * (0.13 + 0.31 * float(i));
            float h = keyAt(placeOf(on.xy)).x;
            if (h > 0.0) sun = min(sun, smoothstep(-0.55, 0.02, on.z - h));
        }
    }

    // How closed in it is: down between two keys, or beside a taller one.
    float open = 1.0;
    vec2 into = hit.xy - key;
    for (int i = 0; i < 4; ++i) {
        vec2 dir = i == 0 ? vec2(1.0, 0.0) : i == 1 ? vec2(-1.0, 0.0) : i == 2 ? vec2(0.0, 1.0) : vec2(0.0, -1.0);
        float h = keyAt(key + dir).x;
        if (h <= 0.0) continue;
        float above = max(h - hit.z, 0.0);
        float beside = max(dot(normal.xy, dir), 0.0);
        open *= 1.0 - beside * (1.0 - 0.86 * exp(-above * 1.7)) * step(0.001, above);
        open *= 1.0 - 0.42 * normal.z * smoothstep(-0.05, 0.46, dot(into, dir)) * clamp(above / 1.1, 0.0, 1.0);
    }

    float g = clamp(0.50 - key.y * 0.062 + key.x * 0.012, 0.0, 1.0);
    vec3 colour = pal(0.20 + 0.72 * g) * (0.93 + 0.14 * hash21(key + 3.0));
    float glint = step(length(key - vec2(-4.0, 3.2)), 1.3);
    colour = mix(colour, vec3(1.0, 0.90, 0.84), 0.62 * glint);

    vec3 c = colour * (facing * sun * 1.55 + 0.36 * open + 0.24 * open * max(normal.y, 0.0));

    // It lights up as it is played, from inside.
    float played = found.z;
    c += colour * open * (0.42 * played + 0.12 * beat) * (0.35 + 0.65 * normal.z);

    vec3 half_ = normalize(to - ray);
    c += vec3(1.0, 0.95, 0.90) * pow(max(dot(normal, half_), 0.0), 70.0) * sun * 0.85;
    c += colour * pow(1.0 - max(dot(normal, -ray), 0.0), 4.0) * 0.45 * open;
    c += pal(0.62) * max(dot(normal, normalize(vec3(0.8, -0.5, 0.2))), 0.0) * 0.18 * open;
    return c / (1.0 + 0.10 * c);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 centre = lw_options.w > 0.0 ? lw_options.yz : vec2(0.5, 0.41);
    float size = lw_options.w > 0.0 ? lw_options.w / WHOLE : 1.0;
    float unit = iResolution.y / 1080.0 * size * 34.0;
    vec2 p = (fragCoord - vec2(centre.x, 1.0 - centre.y) * iResolution.xy) / unit;

    fragColor = vec4(0.0);
    float r2 = dot(p, p);
    if (r2 > 400.0) return;

    vec4 state = kept(0, 0);
    vec4 bands = kept(3, 0);
    float light = wallIsLight();
    float glow = lw_tint.a;

    // A heart beats twice: the kick, and a softer one close behind it.
    float second = (state.w - 0.19) / 0.07;
    float beat = state.z + 0.40 * exp(-second * second) * (0.4 + 0.6 * state.y);
    p /= 1.0 + 0.045 * beat;

    vec4 drawn = vec4(0.0);

    // The light it gives the wall, and its shadow there.
    float shine = exp(-r2 / 105.0) * smoothstep(400.0, 150.0, r2) * (0.25 + 0.75 * bands.x + 0.55 * state.z) * (0.30 + 1.6 * glow);
    drawn = over(drawn, pal(0.40), clamp(shine * mix(0.42, 0.16, light), 0.0, 0.7));

    vec2 cast_ = p + vec2(-0.7, 1.5);
    vec2 texel = vec2(cast_.x + 11.0, 13.0 - cast_.y);
    if (texel.x > 0.0 && texel.x < 22.0 && texel.y > 3.0 && texel.y < 23.0) {
        vec2 whole = floor(texel);
        vec2 part = texel - whole;
        part = part * part * (3.0 - 2.0 * part);
        float much = mix(mix(kept(int(whole.x), int(whole.y)).w, kept(int(whole.x) + 1, int(whole.y)).w, part.x),
                         mix(kept(int(whole.x), int(whole.y) + 1).w, kept(int(whole.x) + 1, int(whole.y) + 1).w, part.x),
                         part.y);
        drawn = over(drawn, vec3(0.0), smoothstep(0.05, 1.0, much) * mix(0.55, 0.42, light));
    }

    if (abs(p.x) < 11.0 && p.y > -9.5 && p.y < 10.5) {
        vec3 from = vec3(-6.2, 6.4, 30.0);
        vec3 ahead = normalize(vec3(0.0, 0.0, 0.9) - from);
        vec3 right = normalize(cross(ahead, vec3(0.0, 1.0, 0.0)));
        vec3 up = cross(right, ahead);

        vec3 sum = vec3(0.0);
        float covered = 0.0;
        for (int i = 0; i < 4; ++i) {
            vec2 q = p + (vec2(float(i & 1), float(i >> 1)) * 0.5 - 0.25) / unit;
            vec3 ray = normalize(q.x * right + q.y * up + ahead * 31.6);
            vec3 hit;
            vec3 normal;
            vec2 key;
            vec4 found;
            if (find(from, ray, hit, normal, key, found)) {
                sum += min(lit(hit, normal, key, found, ray, state.z), vec3(1.0));
                covered += 1.0;
            }
        }
        if (covered > 0.0) drawn = over(drawn, sum / covered, covered / 4.0);
    }

    fragColor = handed(drawn, fragCoord);
}
