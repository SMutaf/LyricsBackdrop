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
#include <utility>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logAutostart, "lw.platform.autostart")

const QString kFileName = QStringLiteral("lyricsbackdrop.desktop");

// The freedesktop autostart directory, which every desktop environment reads.
[[nodiscard]] QString autostartDirectory() {
    const QString configDirectory =
        QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (configDirectory.isEmpty()) {
        return {};
    }

    return QDir(configDirectory).filePath(QStringLiteral("autostart"));
}

class LinuxAutostart final : public IAutostart {
public:
    explicit LinuxAutostart(QString directory) : m_directory(std::move(directory)) {}

    [[nodiscard]] bool isEnabled() const override {
        const QString path = entryPath();
        return !path.isEmpty() && QFileInfo::exists(path);
    }

    bool setEnabled(bool enabled) override {
        const QString path = entryPath();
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
                           "Name=LyricsBackdrop\n"
                           "Comment=Time-synced lyrics on your desktop wallpaper\n"
                           "Exec=%1 --%2\n"
                           "Terminal=false\n"
                           "X-GNOME-Autostart-enabled=true\n")
                .arg(QCoreApplication::applicationFilePath(), QLatin1StringView(kBackgroundOption));

        file.write(contents.toUtf8());
        return file.commit();
    }

    [[nodiscard]] QString describe() const override {
        const QString path = entryPath();
        return path.isEmpty() ? QStringLiteral("(no configuration directory)") : path;
    }

private:
    [[nodiscard]] QString entryPath() const {
        return m_directory.isEmpty() ? QString{} : QDir(m_directory).filePath(kFileName);
    }

    QString m_directory;
};

}  // namespace

std::unique_ptr<IAutostart> createAutostart() {
    return std::make_unique<LinuxAutostart>(autostartDirectory());
}

std::unique_ptr<IAutostart> createAutostartIn(const QString& location) {
    return std::make_unique<LinuxAutostart>(location);
}

}  // namespace lw::platform
