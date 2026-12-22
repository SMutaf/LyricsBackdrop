#version 440

// The psychedelic poster: rings of five colours poured like ink round the
// cover, and two pools of the darkest, above and below, that carry the words.
// The pools' edges are drawn as part of the pattern, so nothing has to be laid
// over the rings to be read.
//
// On a poster of 600 by 840 units, from its middle, with y upwards.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    // The five, the darkest first.
    vec4 c0;
    vec4 c1;
    vec4 c2;
    vec4 c3;
    vec4 c4;
    // How many rings have flowed out from under the cover, how far round
    // the pattern has swayed, and how loud it is.
    float flow;
    float sway;
    float loud;
};

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float soft(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
vec3 toLight(vec3 c) { return pow(max(c, 0.0), vec3(2.2)); }

vec3 inkOf(int i) {
    return toLight(i == 0 ? c0.rgb : i == 1 ? c1.rgb : i == 2 ? c2.rgb : i == 3 ? c3.rgb : c4.rgb);
}

void main() {
    float unit = size.x / 600.0;
    vec2 p = vec2(qt_TexCoord0.x - 0.5, 0.5 - qt_TexCoord0.y) * size / unit;
    float px = 1.0 / unit;

    vec2 q = p - vec2(0.0, 72.0);
    float r = length(q);
    float a = atan(q.y, q.x);

    // Round at the cover, and poured further out of shape the further out.
    vec2 turn = 0.32 * vec2(cos(sway), sin(sway));
    vec2 warp = vec2(soft(p / 150.0 + 3.3 + turn), soft(p / 150.0 + 11.7 - turn)) - 0.5;
    float free = smoothstep(105.0, 330.0, r);
    vec2 z = q + warp * 250.0 * free
             + vec2(sin(p.y / 52.0 + warp.x * 5.0 + sway), cos(p.x / 60.0 + warp.y * 5.0 - sway)) * 17.0 * free;
    float ring = length(z) * (1.0 + 0.055 * free * sin(a * 5.0 + 1.0)) / 31.0 - 0.24 - flow - loud * 0.35 * free;

    float step_ = clamp(fwidth(ring), 0.0, 0.5);
    float within = fract(ring);
    int here = int(mod(floor(ring), 5.0));
    int next = int(mod(floor(ring) + 1.0, 5.0));
    vec3 c = mix(inkOf(here), inkOf(next), smoothstep(1.0 - step_, 1.0, within));
    c *= 1.0 - 0.16 * smoothstep(0.30, 0.0, within);

    // The dark ring the cover sits in.
    float aa = 0.8 * px;
    vec3 deep = inkOf(0);
    c = mix(c, deep, smoothstep(aa, -aa, r - 131.0));

    float top = p.y - (282.0 + 17.0 * sin(p.x / 62.0 + 0.6) + 8.0 * sin(p.x / 27.0));
    c = mix(c, inkOf(4), smoothstep(-10.0 - aa, -10.0 + aa, top));
    c = mix(c, deep, smoothstep(-aa, aa, top));
    float foot = (-188.0 + 17.0 * sin(p.x / 70.0 + 2.2) + 7.0 * sin(p.x / 29.0 + 1.0)) - p.y;
    c = mix(c, inkOf(2), smoothstep(-10.0 - aa, -10.0 + aa, foot));
    c = mix(c, deep, smoothstep(-aa, aa, foot));

    // The paper: a little mottled, a little grain, lit from above.
    c *= 0.95 + 0.10 * soft(p * 0.9);
    c *= 0.94 + 0.09 * p.y / 420.0;
    vec3 colour = pow(max(c, 0.0), vec3(1.0 / 2.2)) + (hash(gl_FragCoord.xy) - 0.5) * 0.022;
    fragColor = vec4(clamp(colour, 0.0, 1.0), 1.0) * qt_Opacity;
}
