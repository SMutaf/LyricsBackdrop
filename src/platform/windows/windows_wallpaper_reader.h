#pragma once

#include <QColor>
#include <QString>

namespace lw::platform {

// Reads the wallpaper the user has set, so the view can draw it underneath
// the lyrics and leave the desktop looking like their desktop.
//
// The lyrics sit in the window that would otherwise be drawing the wallpaper,
// so whatever was there has to be drawn again by us. There is no way to ask
// Windows for the pixels, only for the file it used.
struct DesktopBackground {
    // The image file, empty when the desktop is a plain colour, or when the
    // wallpaper comes from somewhere that does not leave a file behind.
    QString imagePath;

    // The colour behind the wallpaper, which is the whole background when
    // there is no image and shows through where an image does not reach.
    QColor color;

    // How Windows is fitting the image to the screen, as the registry
    // records it: fill, fit, stretch, tile, center or span.
    QString fitMode;
};

// Reads the current background. Cheap: a system call and two registry reads.
[[nodiscard]] DesktopBackground readDesktopBackground();

}  // namespace lw::platform
