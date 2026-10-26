#include "platform/plasma_wallpaper_config.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringList>
#include <QUrl>

namespace lw::platform {
namespace {

const QString kImagePluginId = QStringLiteral("org.kde.image");
const QString kColorPluginId = QStringLiteral("org.kde.color");

// Plasma writes the image as a URL, sometimes as a plain path, and sometimes
// as a directory holding a packaged wallpaper with the pictures inside it.
[[nodiscard]] QString resolveImage(const QString& value) {
    if (value.isEmpty()) {
        return {};
    }

    QString path = value;
    if (path.startsWith(QStringLiteral("file://"))) {
        path = QUrl(path).toLocalFile();
    }

    const QFileInfo info(path);
    if (info.isFile()) {
        return info.absoluteFilePath();
    }

    if (!info.isDir()) {
        // Naming a file that is not there would leave the view waiting on an
        // image that never loads.
        return {};
    }

    // A packaged wallpaper: the pictures sit in a known place inside it, one
    // per screen size, and the largest will do for drawing.
    const QDir images(QDir(path).filePath(QStringLiteral("contents/images")));
    const QFileInfoList files = images.entryInfoList(QDir::Files, QDir::Size | QDir::Reversed);
    return files.isEmpty() ? QString{} : files.constFirst().absoluteFilePath();
}

[[nodiscard]] QColor resolveColor(const QString& value) {
    if (value.isEmpty()) {
        return {};
    }

    // Either a name Qt understands, or the three numbers Plasma writes.
    const QColor named = QColor::fromString(value);
    if (named.isValid()) {
        return named;
    }

    const QStringList parts = value.split(QLatin1Char(','), Qt::SkipEmptyParts);
    if (parts.size() >= 3) {
        return QColor(parts.at(0).trimmed().toInt(),
                      parts.at(1).trimmed().toInt(),
                      parts.at(2).trimmed().toInt());
    }

    return {};
}

// Plasma's section headers are several bracketed parts on one line, as in
// `[Containments][1][Wallpaper][org.kde.image][General]`. No general ini
// reader understands that: Qt's own takes everything between the first
// bracket and the last as a single group name. Reading it by hand is a dozen
// lines and is the only way to get the parts out.
[[nodiscard]] QStringList parseGroupHeader(const QString& line) {
    if (!line.startsWith(QLatin1Char('[')) || !line.endsWith(QLatin1Char(']'))) {
        return {};
    }

    const QString inner = line.mid(1, line.size() - 2);
    return inner.split(QStringLiteral("]["));
}

}  // namespace

bool PlasmaWallpaper::isOurs() const {
    return pluginId == QString::fromUtf8(kLyricsWallpaperPluginId);
}

QString plasmaConfigPath() {
    const QString configDirectory =
        QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (configDirectory.isEmpty()) {
        return {};
    }

    return QDir(configDirectory)
        .filePath(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"));
}

PlasmaWallpaper readPlasmaWallpaper(const QString& configPath) {
    PlasmaWallpaper wallpaper;
    if (configPath.isEmpty()) {
        return wallpaper;
    }

    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return wallpaper;
    }

    // The desktop with the lowest number is the one the brief covers. A
    // second screen's wallpaper says nothing about the first.
    int chosenContainment = -1;

    QString imageValue;
    QString colorValue;
    QStringList group;

    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }

        if (line.startsWith(QLatin1Char('['))) {
            group = parseGroupHeader(line);
            continue;
        }

        // [Containments][N][Wallpaper][<plugin>][General]
        if (group.size() != 5 || group.at(0) != QStringLiteral("Containments") ||
            group.at(2) != QStringLiteral("Wallpaper") ||
            group.at(4) != QStringLiteral("General")) {
            continue;
        }

        bool isNumber = false;
        const int containment = group.at(1).toInt(&isNumber);
        if (!isNumber) {
            continue;
        }

        if (chosenContainment >= 0 && containment > chosenContainment) {
            continue;
        }

        if (containment != chosenContainment) {
            // A desktop earlier than any seen so far, so start again from it.
            chosenContainment = containment;
            imageValue.clear();
            colorValue.clear();
            wallpaper.pluginId.clear();
        }

        const QString plugin = group.at(3);
        if (plugin == kImagePluginId || plugin == kColorPluginId ||
            plugin == QString::fromUtf8(kLyricsWallpaperPluginId)) {
            wallpaper.pluginId = plugin;
        }

        const qsizetype separator = line.indexOf(QLatin1Char('='));
        if (separator <= 0) {
            continue;
        }

        const QString key = line.left(separator).trimmed();
        const QString value = line.sliced(separator + 1).trimmed();

        if (key == QStringLiteral("Image")) {
            imageValue = value;
        } else if (key == QStringLiteral("PreservedWallpaper")) {
            // Written by this application before the user switches to it, so
            // their own wallpaper survives the switch. It wins, because once
            // the switch has happened it is the only record of it.
            if (!value.isEmpty()) {
                imageValue = value;
            }
        } else if (key == QStringLiteral("Color") || key == QStringLiteral("Background")) {
            colorValue = value;
        }
    }

    wallpaper.imagePath = resolveImage(imageValue);
    wallpaper.color = resolveColor(colorValue);
    return wallpaper;
}

}  // namespace lw::platform
