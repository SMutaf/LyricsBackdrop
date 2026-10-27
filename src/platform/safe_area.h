#pragma once

#include <QMargins>
#include <QRect>

namespace lw::platform {

// Room on the screen that the lyrics have to stay out of.
//
// The view is the wallpaper: it is drawn across the whole screen, under the
// desktop's icons and under whatever bar the shell keeps in front of it.
// Anything drawn in that room is drawn where nobody can read it, so it is
// measured and handed to the view as room to keep clear.
//
// The arithmetic is here, apart from the platform calls that produce the
// rectangles, because it is the part that can be wrong on any machine and
// the part a test can ask about on every machine.

// What the shell keeps for itself: the difference between the screen and the
// part of it a window may use. A taskbar at the bottom comes back as a
// bottom margin, a panel on the left as a left margin, and a screen with
// nothing on it as nothing at all.
//
// Empty for rectangles that make no sense together, because a margin guessed
// from nonsense would push the lyrics somewhere nobody asked for.
[[nodiscard]] QMargins marginsKeptByTheShell(const QRect& screen, const QRect& usable);

// The wider of each side. Two things keeping the same edge clear do not add
// up: the icons and the taskbar overlap, and what is needed is enough room
// for both.
[[nodiscard]] QMargins widest(const QMargins& first, const QMargins& second);

// All the room to keep clear, given what the shell holds in front of the
// wallpaper and what the icons take.
//
// The shell's room is kept whatever happens: a word under the taskbar is a
// word nobody will ever see. The icons' room is kept only while the user
// wants it, because the lyrics are behind the icons rather than over them,
// and somebody who likes their words there is not wrong.
[[nodiscard]] QMargins roomToKeep(const QMargins& shell, const QMargins& icons, bool avoidIcons);

}  // namespace lw::platform
