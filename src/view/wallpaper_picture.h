#pragma once

#include <QColor>
#include <QImage>
#include <QSize>
#include <QString>

namespace lw::view {

// The wallpaper as it lies on a screen of that shape: scaled until it covers
// it and cut evenly at both sides, as the wallpaper itself is drawn. No more
// of it than a full HD screen has, which is as much as is seen of it through
// anything drawn here. Turned over, since a shader has a picture's bottom row
// at v = 0.
//
// Reading a photograph takes longer than a frame: not for the thread that
// draws the windows.
[[nodiscard]] QImage wallpaperAsItLies(const QString& path, const QColor& ground, const QSize& screen);

}  // namespace lw::view
