#version 440

// A word on the oval round the statue: its sheet is bent the way the oval runs and seen
// from where she is seen from. As the oval turns back the sheet is flat and turns over like
// a card, so that no word is ever read from behind.

layout(location = 0) in vec4 qt_Vertex;
layout(location = 1) in vec2 qt_MultiTexCoord0;

layout(location = 0) out vec2 v_uv;
// Where on the display it is.
layout(location = 1) out vec2 v_at;
// How far it is from the place behind her where words come from and go to, and how far
// towards the back.
layout(location = 2) out vec2 v_far;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // How she is looked at: from how far, the sine and the cosine of how far down, and the
    // height in the middle.
    vec4 eye;
    // Where on the display her middle is, how high she is, and half the width of the oval.
    vec4 stand;
    // How far round the middle of the word is, which way it is turned, how much it is bent,
    // and how wide its sheet is.
    vec4 bent;
    // How high its line hangs, how much of the sheet is above that and how much below, and
    // half the depth of the oval.
    vec4 hung;
    vec2 shown;
    vec2 hers;
    float high;
    float shade;
    float front;
    vec3 ink;
    vec3 over;
    vec3 ground;
};

// How fast it goes round there, for every step along the oval.
float quick(float angle) {
    vec2 way = vec2(stand.w * cos(angle), hung.w * sin(angle));
    return 1.0 / max(1e-4, length(way));
}

void main() {
    float along = (qt_MultiTexCoord0.x - 0.5) * bent.w * bent.y;

    // That far on along the oval, in four steps, and that far straight on.
    float angle = bent.x;
    float h = along / 4.0;
    for (int i = 0; i < 4; ++i) {
        float a = quick(angle);
        float b = quick(angle + 0.5 * h * a);
        float c = quick(angle + 0.5 * h * b);
        float d = quick(angle + h * c);
        angle += h * (a + 2.0 * b + 2.0 * c + d) / 6.0;
    }
    vec2 round = vec2(stand.w * sin(angle), hung.w * cos(angle));
    vec2 flat_ = vec2(stand.w * sin(bent.x), hung.w * cos(bent.x)) +
                 along * quick(bent.x) * vec2(stand.w * cos(bent.x), -hung.w * sin(bent.x));
    vec2 place = mix(flat_, round, bent.z);

    // The oval lies a little lower in front.
    float y = hung.x - 0.20 * place.y + mix(hung.y, -hung.z, qt_MultiTexCoord0.y) - eye.w;
    float up = y * eye.z - place.y * eye.y;
    float near = y * eye.y + place.y * eye.z;
    float large = eye.x / (eye.x - near) * stand.z;

    v_uv = qt_MultiTexCoord0;
    v_at = vec2(stand.x + place.x * large, stand.y - up * large);
    v_far = vec2(shown.x + shown.y * (qt_MultiTexCoord0.x - 0.5) * bent.w,
                 0.72 * smoothstep(0.42, 1.0, clamp((hung.w - place.y) / (2.0 * hung.w), 0.0, 1.0)));
    gl_Position = qt_Matrix * vec4(v_at, 0.0, 1.0);
}
