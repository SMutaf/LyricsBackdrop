#pragma once

#include "platform/i_wallpaper_host.h"
#include "platform/plasma_wallpaper_config.h"

#include <QColor>
#include <QFileSystemWatcher>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QString>
#include <QUrl>

class QScreen;
class QWindow;

namespace lw::platform {

// The wallpaper host on KDE, which places nothing.
//
// On Windows the application moves its own window onto the desktop. Here it
// cannot: the desktop belongs to the Plasma shell, and the only way into it
// is a wallpaper plugin that the shell loads and draws itself. The view is
// therefore in another process, and this class is what remains of a host once
// the placing is somebody else's job.
//
// What is left is still worth having. The user's wallpaper has to be read
// before they switch to the plugin, because afterwards the plugin is the
// wallpaper and the old one is only remembered in the configuration; and the
// application has to know whether the user has switched yet, so the first run
// can tell them how.
class KdeWallpaperHost final : public IWallpaperHost {
    Q_OBJECT

public:
    explicit KdeWallpaperHost(QObject* parent = nullptr);

    // Always fails, and says why. The view here is a plugin, not a window.
    [[nodiscard]] bool attach(QWindow* window) override;
    void detach() override;
    [[nodiscard]] bool isAttached() const override;

    void setTargetScreen(QScreen* screen) override;
    [[nodiscard]] QRect targetGeometry() const override;

    [[nodiscard]] QUrl wallpaperImageUrl() const override;
    [[nodiscard]] QColor desktopColor() const override;

    [[nodiscard]] bool isDesktopVisible() const override;

    [[nodiscard]] QString diagnostics() const override;

    // Whether the user has switched their desktop to this plugin. The first
    // run flow asks so that it can explain how.
    [[nodiscard]] bool isPluginInUse() const;

    // The configuration file being watched. Replaceable for testing.
    void setConfigPath(const QString& path);
    [[nodiscard]] QString configPath() const;

private:
    void reread();

    QString m_configPath;
    QFileSystemWatcher m_watcher;
    PlasmaWallpaper m_wallpaper;
    QPointer<QScreen> m_screen;
};

}  // namespace lw::platform
