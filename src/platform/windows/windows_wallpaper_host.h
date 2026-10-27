#pragma once

#include "platform/i_wallpaper_host.h"
#include "platform/windows/desktop_hierarchy.h"

#include <QColor>
#include <QMargins>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QString>
#include <QTimer>
#include <QUrl>

#include <memory>

class QScreen;
class QWindow;

namespace lw::platform {

class FullscreenWatcher;
class WindowsShellWatcher;

// Puts the view between the wallpaper and the desktop icons on Windows.
//
// The placing itself is one call; everything else here is keeping it placed.
// Explorer can be restarted at any moment, by a crash or by hand, and takes
// the window the view was living in with it, leaving the view parented to
// nothing. The view has to find its way back in without the user doing
// anything, which is what most of this class is for.
class WindowsWallpaperHost final : public IWallpaperHost {
    Q_OBJECT

public:
    // Explorer needs a moment to rebuild its windows after a restart before
    // there is anything to attach to.
    static constexpr int kReattachDelayMs = 1200;

    explicit WindowsWallpaperHost(QObject* parent = nullptr);
    ~WindowsWallpaperHost() override;

    [[nodiscard]] bool attach(QWindow* window) override;
    void detach() override;
    [[nodiscard]] bool isAttached() const override;

    void setTargetScreen(QScreen* screen) override;
    [[nodiscard]] QRect targetGeometry() const override;

    [[nodiscard]] QUrl wallpaperImageUrl() const override;
    [[nodiscard]] QColor desktopColor() const override;

    [[nodiscard]] bool isDesktopVisible() const override;

    [[nodiscard]] QMargins safeAreaMargins() const override;
    [[nodiscard]] QMargins iconAreaMargins() const override;

    [[nodiscard]] QString diagnostics() const override;

    // How the desktop turned out to be arranged, for the diagnostics tool.
    [[nodiscard]] DesktopLayout layout() const;

private:
    void readWallpaper();
    void applyGeometry();
    void measureSafeArea();

    // The lyrics follow whichever screen they are on, so the room that
    // screen keeps for a taskbar is followed too.
    void watchTheWorkArea();
    void onExplorerRestarted();
    void reattach();
    void setAttached(bool attached);

    QPointer<QWindow> m_window;
    QPointer<QScreen> m_screen;

    // Dropped and made again whenever the screen changes, so only the screen
    // the lyrics are on is listened to.
    QMetaObject::Connection m_workAreaConnection;

    std::unique_ptr<WindowsShellWatcher> m_shellWatcher;
    std::unique_ptr<FullscreenWatcher> m_fullscreenWatcher;

    QTimer m_reattachTimer;

    DesktopLayout m_layout = DesktopLayout::Unknown;
    QUrl m_wallpaperUrl;
    QColor m_desktopColor;
    QMargins m_safeArea;
    QMargins m_iconArea;
    QString m_fitMode;
    bool m_attached = false;
};

}  // namespace lw::platform
