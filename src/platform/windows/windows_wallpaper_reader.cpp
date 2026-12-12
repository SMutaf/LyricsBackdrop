#include "platform/windows/windows_wallpaper_reader.h"

#include <QDir>
#include <QFileInfo>
#include <QImageReader>
#include <QLoggingCategory>
#include <QSettings>
#include <QStringList>
#include <QVariant>

#include <array>
#include <windows.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logWallpaper, "lw.platform.wallpaper")

const QString kDesktopKey = QStringLiteral(R"(HKEY_CURRENT_USER\Control Panel\Desktop)");
const QString kColorsKey = QStringLiteral(R"(HKEY_CURRENT_USER\Control Panel\Colors)");
const QString kWallpapersKey =
    QStringLiteral(R"(HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Explorer\Wallpapers)");

// What the Settings app says the desktop is. Its own record, and the only
// one that says a plain colour is a plain colour: the converted copy below
// keeps the last picture after the desktop has been made a colour, and read
// on its own it brought back a wallpaper the user had already taken away.
enum class BackgroundKind { Unknown, Picture, Colour, Slideshow, Spotlight };

[[nodiscard]] BackgroundKind readBackgroundKind() {
    const QSettings wallpapers(kWallpapersKey, QSettings::NativeFormat);
    const QVariant type = wallpapers.value(QStringLiteral("BackgroundType"));
    if (!type.isValid()) {
        return BackgroundKind::Unknown;
    }

    switch (type.toInt()) {
    case 0:
        return BackgroundKind::Picture;
    case 1:
        return BackgroundKind::Colour;
    case 2:
        return BackgroundKind::Slideshow;
    case 3:
        return BackgroundKind::Spotlight;
    default:
        return BackgroundKind::Unknown;
    }
}

// Windows keeps a converted copy of the current wallpaper here. It is the
// only thing left to draw when the original is on a drive that is not
// present, or when the picture came from a source that keeps no file, such as
// the daily image Windows offers.
[[nodiscard]] QString transcodedWallpaperPath() {
    // The roaming directory itself, rather than this application's folder
    // inside it, which is what QStandardPaths would give.
    const QString roaming = QString::fromLocal8Bit(qgetenv("APPDATA"));
    if (roaming.isEmpty()) {
        return {};
    }

    return QDir(roaming).filePath(QStringLiteral("Microsoft/Windows/Themes/TranscodedWallpaper"));
}

// Windows leaves a stub of a file behind when the desktop is a plain colour
// rather than a picture, so the file being there proves nothing. Reading its
// header does, and costs nothing: it is not decoded.
[[nodiscard]] bool isReadableImage(const QString& path) {
    QImageReader reader(path);
    return reader.canRead() && !reader.size().isEmpty();
}

[[nodiscard]] QString readWallpaperPath() {
    std::array<wchar_t, MAX_PATH + 1> buffer{};
    if (SystemParametersInfoW(
            SPI_GETDESKWALLPAPER, static_cast<UINT>(buffer.size()), buffer.data(), 0) != FALSE) {
        const QString path = QString::fromWCharArray(buffer.data());
        if (!path.isEmpty() && QFileInfo::exists(path) && isReadableImage(path)) {
            return path;
        }
    }

    const BackgroundKind kind = readBackgroundKind();

    // A plain colour: there is no picture, whatever is still lying about.
    if (kind == BackgroundKind::Colour) {
        return {};
    }

    // A slideshow names no picture to the call above, and Windows no longer
    // always writes the one it is showing to the converted copy either. It
    // does keep the picture's own name.
    if (kind == BackgroundKind::Slideshow) {
        const QSettings wallpapers(kWallpapersKey, QSettings::NativeFormat);
        const QString current = wallpapers.value(QStringLiteral("CurrentWallpaperPath")).toString();
        if (!current.isEmpty() && QFileInfo::exists(current) && isReadableImage(current)) {
            return current;
        }
    }

    const QString transcoded = transcodedWallpaperPath();
    if (!transcoded.isEmpty() && isReadableImage(transcoded)) {
        qCDebug(logWallpaper) << "using the converted copy Windows keeps";
        return transcoded;
    }

    return {};
}

// How Windows fits the image, recorded as two separate values that only mean
// anything together.
[[nodiscard]] QString readFitMode() {
    const QSettings desktop(kDesktopKey, QSettings::NativeFormat);

    if (desktop.value(QStringLiteral("TileWallpaper")).toString() == QStringLiteral("1")) {
        return QStringLiteral("tile");
    }

    const QVariant style = desktop.value(QStringLiteral("WallpaperStyle"));
    if (!style.isValid()) {
        // Absent means the default, which is fill. Reading it as the zero an
        // empty string parses to would mean "center" instead.
        return QStringLiteral("fill");
    }

    switch (style.toString().toInt()) {
    case 0:
        return QStringLiteral("center");
    case 2:
        return QStringLiteral("stretch");
    case 6:
        return QStringLiteral("fit");
    case 22:
        return QStringLiteral("span");
    case 10:
    default:
        return QStringLiteral("fill");
    }
}

[[nodiscard]] QColor readBackgroundColor() {
    // Three numbers separated by spaces, which is how the control panel has
    // always written it.
    const QSettings colors(kColorsKey, QSettings::NativeFormat);
    const QStringList parts = colors.value(QStringLiteral("Background"))
                                  .toString()
                                  .split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (parts.size() == 3) {
        return QColor(parts.at(0).toInt(), parts.at(1).toInt(), parts.at(2).toInt());
    }

    const COLORREF system = GetSysColor(COLOR_DESKTOP);
    return QColor(GetRValue(system), GetGValue(system), GetBValue(system));
}

}  // namespace

DesktopBackground readDesktopBackground() {
    DesktopBackground background;
    background.imagePath = readWallpaperPath();
    background.fitMode = readFitMode();
    background.color = readBackgroundColor();
    return background;
}

}  // namespace lw::platform
