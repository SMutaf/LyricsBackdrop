#include "platform/i_autostart.h"

#include <QCoreApplication>
#include <QDir>
#include <QLoggingCategory>
#include <QSettings>
#include <QString>

#include <memory>
#include <utility>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logAutostart, "lw.platform.autostart")

// The per-user key, so no administrator rights are needed and nothing is
// changed for anybody else on the machine.
const QString kRunKey =
    QStringLiteral(R"(HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run)");

const QString kEntryName = QStringLiteral("LyricsBackdrop");

[[nodiscard]] QString loginCommand() {
    // Quoted because Program Files has a space in it, and an unquoted path
    // with a space is read as a command plus arguments.
    return QStringLiteral("\"%1\" --%2")
        .arg(QDir::toNativeSeparators(QCoreApplication::applicationFilePath()),
             QLatin1StringView(kBackgroundOption));
}

class WindowsAutostart final : public IAutostart {
public:
    explicit WindowsAutostart(QString runKey) : m_runKey(std::move(runKey)) {}

    [[nodiscard]] bool isEnabled() const override {
        const QSettings run(m_runKey, QSettings::NativeFormat);
        return !run.value(kEntryName).toString().isEmpty();
    }

    bool setEnabled(bool enabled) override {
        QSettings run(m_runKey, QSettings::NativeFormat);

        if (enabled) {
            run.setValue(kEntryName, loginCommand());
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
        return QStringLiteral(R"(%1\%2)").arg(m_runKey, kEntryName);
    }

private:
    QString m_runKey;
};

}  // namespace

std::unique_ptr<IAutostart> createAutostart() {
    return std::make_unique<WindowsAutostart>(kRunKey);
}

std::unique_ptr<IAutostart> createAutostartIn(const QString& location) {
    return std::make_unique<WindowsAutostart>(location);
}

}  // namespace lw::platform
