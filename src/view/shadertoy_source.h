#pragma once

#include <QByteArray>
#include <QString>

#include <rhi/qshader.h>

namespace lw::view::shadertoy {

// Turning a shader written for Shadertoy into one the graphics device runs.
//
// What Shadertoy asks of a shader is a mainImage(out vec4, in vec2): given
// a pixel, its colour. Everything around that -- the clock, the size of
// the screen, the sound in iChannel0 -- Shadertoy declares itself, ahead of
// the shader, and calls mainImage from a main of its own after it. That is
// what is done here, written for the graphics device behind Qt rather than
// for a browser: Vulkan-style GLSL 4.40, which Qt turns into whatever the
// machine runs (Direct3D, Vulkan, Metal or OpenGL).
//
// Where the uniform block puts each number, which the item writing it and
// the declaration below have to agree on. std140: a vec3 takes the room of
// a vec4, and an array's elements are sixteen bytes apart.
inline constexpr int kResolutionAt = 0;
inline constexpr int kTimeAt = 12;
inline constexpr int kMouseAt = 16;
inline constexpr int kTimeDeltaAt = 32;
inline constexpr int kFrameAt = 36;
inline constexpr int kFrameRateAt = 40;
inline constexpr int kSampleRateAt = 44;
inline constexpr int kDateAt = 48;
inline constexpr int kChannelResolutionAt = 64;
inline constexpr int kFlipAt = 128;
inline constexpr int kAdditiveAt = 132;
inline constexpr int kBufferAt = 136;
// Ours: when set, the shader's own alpha says how much of each pixel it
// covers, and what it leaves uncovered shows the scene -- the wallpaper --
// through. Shadertoy ignores alpha, so most shaders leave it anything.
inline constexpr int kSeeThroughAt = 140;
inline constexpr int kChannelTimeAt = 144;
// Ours, after everything Shadertoy has: the drums, as lw_drums -- kick,
// snare, hi-hat and the beat, each from nothing to one, rising when it
// lands and falling back after. Shadertoy has nothing like it; a shader
// written here can answer a kick instead of guessing one from the spectrum.
inline constexpr int kDrumsAt = 208;
// And the layer's own settings, for a shader that answers them: lw_tint,
// the colour chosen (white for none) and in its alpha the glow; and
// lw_options: x one while the song's cover is to be shown, and y, z, w
// where a shader that places itself is put -- its middle across and down
// the screen, from nought to one, and its size as a share of the
// screen's height -- or nought for one that is not put anywhere.
inline constexpr int kTintAt = 224;
inline constexpr int kOptionsAt = 240;
// And what is round the shader, as lw_scene: x how far through the song it
// is, from nought to one; y how far down the screen the desktop leaves
// free, which is where a taskbar starts, one where there is none; z how
// light the wallpaper is, from black to white; and w nothing yet. A theme
// that shows the song's time, stands on the taskbar, or has to be seen
// over a light wallpaper as well as a dark one reads them.
inline constexpr int kSceneAt = 256;
inline constexpr int kUniformBytes = 272;

// How many channels a shader may read. Alone, a shader has the sound in
// the first and black in the rest, so one that declares them still builds.
// After a Buffer A, the picture has Buffer A in the first and the sound in
// the second; Buffer A itself is handed the sound in the first.
inline constexpr int kChannels = 4;

// Where the source for a setting is: builtin:name is one of those that
// come with the application; a full path is itself; anything else is
// looked for beside the user's own themes.
[[nodiscard]] QString pathOf(const QString& setting);

// The shader as given, with Shadertoy's declarations ahead of it and a
// main after it.
[[nodiscard]] QByteArray wrapped(const QByteArray& mainImageSource);

// The shader with the parts it asks for put in. A line of its own saying
// #include "name.glsl" stands for the file of that name in the same folder,
// which several shaders can then share; a name with a folder in it is left as
// it is, and so refused by the compiler. A part cannot ask for another. The
// lines after one are still counted as the shader's own file has them.
[[nodiscard]] QByteArray withParts(const QByteArray& source, const QString& folder);

// How many lines go ahead of the shader's own, so that a line a compiler
// complains about can be told back as the line in the file.
[[nodiscard]] int linesAhead();

// The shader turned into what the graphics device runs, or why not.
struct Baked {
    QShader shader;
    QString error;
};

// Which graphics device the shader is for. Baking for every one of them
// takes six times as long as baking for the one in use, and a shader is
// baked while a frame waits for it.
enum class Device {
    Any,
    Direct3D,
    Vulkan,
    OpenGL,
    Metal,
};

// Baked once for each source and device, and kept for as long as the
// application runs: the same shader asked for again -- another card in the
// gallery, the same card drawn again -- is handed the one already made.
[[nodiscard]] Baked baked(const QByteArray& wrappedSource, Device device = Device::Any);

}  // namespace lw::view::shadertoy
