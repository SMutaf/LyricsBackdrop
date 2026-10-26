#include "platform/linux/kde_wallpaper_host.h"

#include <QFileInfo>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QScreen>
#include <QStringList>
#include <QWindow>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logKdeHost, "lw.platform.wallpaperhost")

}  // namespace

KdeWallpaperHost::KdeWallpaperHost(QObject* parent) : IWallpaperHost(parent) {
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString& path) {
        // Plasma rewrites the file rather than editing it, which drops the
        // watch, so it is put back each time.
        if (!m_watcher.files().contains(path)) {
            m_watcher.addPath(path);
        }
        reread();
    });

    setConfigPath(plasmaConfigPath());
}

void KdeWallpaperHost::setConfigPath(const QString& path) {
    if (!m_watcher.files().isEmpty()) {
        m_watcher.removePaths(m_watcher.files());
    }

    m_configPath = path;
    if (!m_configPath.isEmpty() && QFileInfo::exists(m_configPath)) {
        m_watcher.addPath(m_configPath);
    }

    reread();
}

QString KdeWallpaperHost::configPath() const {
    return m_configPath;
}

void KdeWallpaperHost::reread() {
    const PlasmaWallpaper previous = m_wallpaper;
    m_wallpaper = readPlasmaWallpaper(m_configPath);

    if (m_wallpaper.imagePath != previous.imagePath || m_wallpaper.color != previous.color) {
        emit wallpaperChanged();
    }
}

bool KdeWallpaperHost::attach(QWindow* window) {
    Q_UNUSED(window)

    qCInfo(logKdeHost) << "nothing to attach: on this desktop the view is a wallpaper plugin"
                       << "that the shell loads, not a window the application places";
    return false;
}

void KdeWallpaperHost::detach() {}

bool KdeWallpaperHost::isAttached() const {
    return false;
}

void KdeWallpaperHost::setTargetScreen(QScreen* screen) {
    if (m_screen == screen) {
        return;
    }

    m_screen = screen;
    emit targetGeometryChanged();
}

QRect KdeWallpaperHost::targetGeometry() const {
    const QScreen* screen = m_screen.isNull() ? QGuiApplication::primaryScreen() : m_screen.data();
    return screen != nullptr ? screen->geometry() : QRect{};
}

QUrl KdeWallpaperHost::wallpaperImageUrl() const {
    return m_wallpaper.imagePath.isEmpty() ? QUrl{} : QUrl::fromLocalFile(m_wallpaper.imagePath);
}

QColor KdeWallpaperHost::desktopColor() const {
    return m_wallpaper.color;
}

bool KdeWallpaperHost::isDesktopVisible() const {
    // Not implemented here. A normal application on Wayland is not told what
    // other windows are doing, by design, so answering this needs the
    // compositor's cooperation and a route of its own. Saying the desktop is
    // visible means the view keeps animating when it might not need to, which
    // costs battery but is never wrong on screen.
    return true;
}

bool KdeWallpaperHost::isPluginInUse() const {
    return m_wallpaper.isOurs();
}

QString KdeWallpaperHost::diagnostics() const {
    QStringList lines;
    lines.append(QStringLiteral("desktop: KDE Plasma; the view is a wallpaper plugin"));
    lines.append(QStringLiteral("plasma configuration: %1")
                     .arg(m_configPath.isEmpty() ? QStringLiteral("(not found)") : m_configPath));
    lines.append(QStringLiteral("wallpaper plugin in use: %1")
                     .arg(m_wallpaper.pluginId.isEmpty() ? QStringLiteral("(unknown)")
                                                         : m_wallpaper.pluginId));
    lines.append(QStringLiteral("this plugin selected: %1")
                     .arg(isPluginInUse() ? QStringLiteral("yes") : QStringLiteral("no")));
    lines.append(QStringLiteral("wallpaper: %1")
                     .arg(m_wallpaper.imagePath.isEmpty() ? QStringLiteral("(a plain colour)")
                                                          : m_wallpaper.imagePath));
    lines.append(QStringLiteral("desktop colour: %1")
                     .arg(m_wallpaper.color.isValid() ? m_wallpaper.color.name()
                                                      : QStringLiteral("(not set)")));
    return lines.join(QLatin1Char('\n'));
}

}  // namespace lw::platform
