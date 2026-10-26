#include "app/settings_window.h"

#include "app/logging.h"
#include "app/settings.h"
#include "platform/i_autostart.h"

#include <QDesktopServices>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlContext>
#include <QQuickView>
#include <QScreen>
#include <QUrl>
#include <QVariant>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logSettingsWindow, "lw.app.settings")

}  // namespace

SettingsWindow::SettingsWindow(Settings& settings,
                               platform::IAutostart* autostart,
                               const QStringList& themes,
                               QObject* parent)
    : QObject(parent), m_settings(settings), m_autostart(autostart), m_themes(themes) {
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &SettingsWindow::screensChanged);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &SettingsWindow::screensChanged);
}

SettingsWindow::~SettingsWindow() = default;

void SettingsWindow::show() {
    if (!m_window) {
        m_window = std::make_unique<QQuickView>();
        m_window->setTitle(QStringLiteral("lyrics-wallpaper"));
        m_window->setResizeMode(QQuickView::SizeRootObjectToView);
        m_window->resize(560, 680);
        m_window->setMinimumSize(QSize(460, 520));

        m_window->rootContext()->setContextProperty(QStringLiteral("settings"), &m_settings);
        m_window->rootContext()->setContextProperty(QStringLiteral("window"), this);
        m_window->setSource(QUrl(QStringLiteral("qrc:/lw/app/SettingsWindow.qml")));

        if (m_window->status() == QQuickView::Error) {
            qCWarning(logSettingsWindow) << "the settings window could not be loaded";
            m_window.reset();
            return;
        }
    }

    m_window->show();
    m_window->raise();
    m_window->requestActivate();
}

QStringList SettingsWindow::availableThemes() const {
    return m_themes;
}

QStringList SettingsWindow::availableScreens() const {
    // An empty first entry is the default the brief asks for: the primary
    // screen, whichever that turns out to be.
    QStringList names{QString{}};
    const QList<QScreen*> screens = QGuiApplication::screens();
    for (const QScreen* screen : screens) {
        names.append(screen->name());
    }
    return names;
}

bool SettingsWindow::autostartSupported() const {
    return m_autostart != nullptr;
}

QString SettingsWindow::autostartLocation() const {
    return m_autostart != nullptr ? m_autostart->describe() : QString{};
}

bool SettingsWindow::isFirstRun() const {
    return !m_settings.firstRunComplete();
}

bool SettingsWindow::isPlasmaPluginNeeded() const {
    // On KDE the lyrics are a wallpaper the user chooses, so the first run
    // has to say so; everywhere else the application places them itself.
#ifdef Q_OS_WIN
    return false;
#else
    return true;
#endif
}

QString SettingsWindow::logLocation() const {
    return Logging::currentPath();
}

void SettingsWindow::finishFirstRun() {
    m_settings.setFirstRunComplete(true);
    emit firstRunChanged();
}

void SettingsWindow::openLogFolder() const {
    const QString path = Logging::currentPath();
    if (path.isEmpty()) {
        return;
    }

    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}

void SettingsWindow::requestClearCache() {
    emit clearCacheRequested();
}

}  // namespace lw::app
