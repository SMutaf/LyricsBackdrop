#include "platform/i_autostart.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QSaveFile>
#include <QStandardPaths>
#include <QString>

#include <memory>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logAutostart, "lw.platform.autostart")

const QString kFileName = QStringLiteral("lyrics-wallpaper.desktop");

// The freedesktop autostart directory, which every desktop environment reads.
[[nodiscard]] QString autostartPath() {
    const QString configDirectory =
        QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (configDirectory.isEmpty()) {
        return {};
    }

    return QDir(configDirectory).filePath(QStringLiteral("autostart/") + kFileName);
}

class LinuxAutostart final : public IAutostart {
public:
    [[nodiscard]] bool isEnabled() const override {
        const QString path = autostartPath();
        return !path.isEmpty() && QFileInfo::exists(path);
    }

    bool setEnabled(bool enabled) override {
        const QString path = autostartPath();
        if (path.isEmpty()) {
            return false;
        }

        if (!enabled) {
            return !QFileInfo::exists(path) || QFile::remove(path);
        }

        const QDir directory = QFileInfo(path).absoluteDir();
        if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
            qCWarning(logAutostart) << "could not create" << directory.absolutePath();
            return false;
        }

        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qCWarning(logAutostart) << "could not write" << path << file.errorString();
            return false;
        }

        const QString contents =
            QStringLiteral("[Desktop Entry]\n"
                           "Type=Application\n"
                           "Name=lyrics-wallpaper\n"
                           "Comment=Time-synced lyrics on your desktop wallpaper\n"
                           "Exec=%1\n"
                           "Terminal=false\n"
                           "X-GNOME-Autostart-enabled=true\n")
                .arg(QCoreApplication::applicationFilePath());

        file.write(contents.toUtf8());
        return file.commit();
    }

    [[nodiscard]] QString describe() const override {
        const QString path = autostartPath();
        return path.isEmpty() ? QStringLiteral("(no configuration directory)") : path;
    }
};

}  // namespace

std::unique_ptr<IAutostart> createAutostart() {
    return std::make_unique<LinuxAutostart>();
}

}  // namespace lw::platform
