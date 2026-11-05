#version 440

// Where every filament has been, kept.
//
// The sheet this used to draw on is gone. A sheet washed a little every
// frame keeps a little of everything forever, which is a haze; and what
// survives the wash is a smear of where a filament was rather than a line
// through where it went. No amount of tuning turns one into the other.
//
// So each filament keeps the last few dozen places it has been, in a column
// of its own, and the strand is drawn as a polyline through them. This pass
// keeps that record: one row of it is the places reached this frame, and
// every other row is carried over from last frame untouched.
//
// It is written whole rather than a row at a time. Writing one row means
// a one-row viewport into a target that survives between frames, and then
// agreeing with the drawing about which way up the rows go — and that is
// the kind of agreement that breaks quietly. Written whole, through the
// same sampling the drawing uses, there is nothing to agree about: the
// texel this fragment lands in is the texel that fragment reads.

layout(location = 0) in vec2 v_at;
layout(location = 0) out vec4 fragColor;

layout(binding = 1) uniform sampler2D before;
layout(binding = 2) uniform sampler2D isAt;

layout(std140, binding = 0) uniform buf {
    // How many filaments there are and how many places each keeps.
    float count;
    float rows;

    // Which row the places reached this frame go in. It walks the column
    // and wraps, so nothing is ever moved.
    float head;

    // How brightly this moment is drawn, which the top of the sound sets:
    // a bright passage is a brighter drawing rather than a bigger one.
    float brightness;

// Whether a fragment's place down the target runs the opposite way to a
// texel's place down the texture.
//
// On some graphics devices the top of clip space is the first row of the
// framebuffer and on others it is the last, while the first texel of a
// texture is always its first row. Where the two disagree, a pass that
// reads a texture at the place it is writing reads the mirror image of
// where it is writing -- so a record copied over itself comes out upside
// down, one frame at a time, and nothing in it means what it meant.
//
// It is one line of arithmetic and a year of confusion. Whoever draws this
// works it out once and says so here.
    float flip;
};

void main() {
    vec2 me = vec2(v_at.x, flip > 0.5 ? 1.0 - v_at.y : v_at.y);

    float row = floor(me.y * rows);

    // Every row but one is last frame's, carried across as it was.
    if (abs(row - head) > 0.5) {
        fragColor = texture(before, me);
        return;
    }

    // The state is one texel tall, so a filament is a place along it and
    // nothing has to be worked out about rows.
    vec4 state = texture(isAt, vec2(me.x, 0.5));

    // Off the sheet is where a filament waits when it is not in use, and a
    // line drawn to it would cross the whole picture. Marked here so the
    // drawing can leave it out.
    bool real = state.x > -1.0 && state.x < 2.0 && state.y > -1.0 && state.y < 2.0;

    fragColor = vec4(state.xy, real ? 1.0 : 0.0, brightness);
}
