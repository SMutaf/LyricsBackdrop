#pragma once

#include <QColor>
#include <QString>

namespace lw::platform {

// What Plasma's desktop configuration says the wallpaper is.
struct PlasmaWallpaper {
    // The image file, empty when the desktop is a plain colour or a slideshow
    // that has not been resolved to a file.
    QString imagePath;

    // The colour behind it, which is the whole background when there is no
    // image.
    QColor color;

    // Which wallpaper plugin is in use. The application reads this to know
    // whether the user has switched to ours yet.
    QString pluginId;

    [[nodiscard]] bool isOurs() const;
};

// The plugin identifier this project installs under.
inline constexpr const char* kLyricsWallpaperPluginId = "com.github.smutaf.lyricswallpaper";

// Reads Plasma's desktop configuration.
//
// Plasma keeps it in an ini file, with one section per screen and nested
// sections for the wallpaper plugin in use. Only the first desktop is read:
// the brief covers the primary screen, and a second screen's wallpaper says
// nothing about the first.
//
// Taking a path rather than finding one means the parsing can be tested
// without a KDE installation, which is most of what can go wrong here.
[[nodiscard]] PlasmaWallpaper readPlasmaWallpaper(const QString& configPath);

// Where Plasma keeps that file.
[[nodiscard]] QString plasmaConfigPath();

}  // namespace lw::platform
