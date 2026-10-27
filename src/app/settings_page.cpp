#include "app/settings_page.h"

#include "app/logging.h"
#include "app/settings.h"
#include "platform/i_autostart.h"

#include <QDesktopServices>
#include <QFileInfo>
#include <QGuiApplication>
#include <QList>
#include <QScreen>
#include <QUrl>

namespace lw::app {

SettingsPage::SettingsPage(Settings& settings, platform::IAutostart* autostart, QObject* parent)
    : QObject(parent), m_settings(settings), m_autostart(autostart) {
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &SettingsPage::screensChanged);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &SettingsPage::screensChanged);
}

SettingsPage::~SettingsPage() = default;

QStringList SettingsPage::availableScreens() const {
    // An empty first entry is the default the brief asks for: the primary
    // screen, whichever that turns out to be.
    QStringList names{QString{}};
    const QList<QScreen*> screens = QGuiApplication::screens();
    for (const QScreen* screen : screens) {
        names.append(screen->name());
    }
    return names;
}

bool SettingsPage::autostartSupported() const {
    return m_autostart != nullptr;
}

QString SettingsPage::autostartLocation() const {
    return m_autostart != nullptr ? m_autostart->describe() : QString{};
}

bool SettingsPage::isFirstRun() const {
    return !m_settings.firstRunComplete();
}

bool SettingsPage::isPlasmaPluginNeeded() const {
    // On KDE the lyrics are a wallpaper the user chooses, so the first run
    // has to say so; everywhere else the application places them itself.
#ifdef Q_OS_WIN
    return false;
#else
    return true;
#endif
}

QString SettingsPage::logLocation() const {
    return Logging::currentPath();
}

void SettingsPage::finishFirstRun() {
    m_settings.setFirstRunComplete(true);
    emit firstRunChanged();
}

void SettingsPage::openLogFolder() const {
    const QString path = Logging::currentPath();
    if (path.isEmpty()) {
        return;
    }

    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}

void SettingsPage::requestClearCache() {
    emit clearCacheRequested();
}

}  // namespace lw::app
