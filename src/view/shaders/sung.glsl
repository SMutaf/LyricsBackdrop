// When each word of a line comes, for a shader that has the whole line as one picture.
//
// The words are written in colours that say it: how green one is, as a share of how red, is
// how far into the line it is sung, as a share of told.w, which is how far into it the last
// one is. And told.x is how far into the line the song is, told.y how long
// it has stood paused and told.z how long the line has been seen. Where nobody knows when
// they are sung, or the line is over, every word has been there for long.

// How long ago the word that is there came, or how long until it does, below nothing.
float since(vec4 at, vec4 told) {
    float ago = told.x - at.g / max(at.r, 0.002) * told.w;
    return ago < 0.0 ? ago : min(ago + told.y, told.z);
}

// How much of that point is a word that has come, each taking so long to be there.
float sung(vec4 at, vec4 told, float takes) {
    return at.a * smoothstep(0.0, 1.0, since(at, told) / takes);
}

// How much of it is the one word that is sung at that share of the line, and no other: for
// a word on its way in, which is looked for elsewhere than where it stands.
float only(vec4 at, float share) {
    return at.a * step(abs(at.g / max(at.r, 0.002) - share), 0.012);
}
