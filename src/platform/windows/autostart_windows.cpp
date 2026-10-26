#include "platform/i_autostart.h"

#include <QCoreApplication>
#include <QDir>
#include <QLoggingCategory>
#include <QSettings>
#include <QString>

#include <memory>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logAutostart, "lw.platform.autostart")

// The per-user key, so no administrator rights are needed and nothing is
// changed for anybody else on the machine.
const QString kRunKey =
    QStringLiteral(R"(HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run)");

const QString kEntryName = QStringLiteral("lyrics-wallpaper");

[[nodiscard]] QString quotedExecutablePath() {
    // Quoted because Program Files has a space in it, and an unquoted path
    // with a space is read as a command plus arguments.
    return QStringLiteral("\"%1\"").arg(
        QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
}

class WindowsAutostart final : public IAutostart {
public:
    [[nodiscard]] bool isEnabled() const override {
        const QSettings run(kRunKey, QSettings::NativeFormat);
        return !run.value(kEntryName).toString().isEmpty();
    }

    bool setEnabled(bool enabled) override {
        QSettings run(kRunKey, QSettings::NativeFormat);

        if (enabled) {
            run.setValue(kEntryName, quotedExecutablePath());
        } else {
            run.remove(kEntryName);
        }

        run.sync();
        if (run.status() != QSettings::NoError) {
            qCWarning(logAutostart) << "could not change the login entry";
            return false;
        }

        return isEnabled() == enabled;
    }

    [[nodiscard]] QString describe() const override {
        return QStringLiteral(R"(%1\%2)").arg(kRunKey, kEntryName);
    }
};

}  // namespace

std::unique_ptr<IAutostart> createAutostart() {
    return std::make_unique<WindowsAutostart>();
}

}  // namespace lw::platform
