#pragma once

#include "platform/i_wallpaper_host.h"
#include "platform/windows/desktop_hierarchy.h"

#include <QColor>
#include <QDateTime>
#include <QFileSystemWatcher>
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

    // How long the wallpaper's file has to have been left alone before it
    // is read: Windows writes a new picture over the old one in place.
    static constexpr int kWallpaperSettleMs = 700;
    // How often to try again to read a picture that was still being
    // written, and how many times before giving up until the next change.
    static constexpr int kWallpaperRetries = 12;
    // And how often to look whether it changed with nothing said, which a
    // slideshow and the Settings app both do.
    static constexpr int kWallpaperCheckMs = 15000;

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

    [[nodiscard]] QString diagnostics() const override;

    // How the desktop turned out to be arranged, for the diagnostics tool.
    [[nodiscard]] DesktopLayout layout() const;

private:
    void readWallpaper();
    void watchWallpaper(const QString& path);
    [[nodiscard]] QString snapshotOf(const QString& path, const QDateTime& stamp, qint64 size) const;
    void applyGeometry();
    void onExplorerRestarted();
    void reattach();
    void setAttached(bool attached);

    QPointer<QWindow> m_window;
    QPointer<QScreen> m_screen;

    std::unique_ptr<WindowsShellWatcher> m_shellWatcher;
    std::unique_ptr<FullscreenWatcher> m_fullscreenWatcher;

    QTimer m_reattachTimer;

    // The wallpaper's file, watched, and the picture shown, which is a copy
    // of it taken once it was whole, so that a picture half written over
    // is never what is drawn.
    QFileSystemWatcher m_wallpaperWatcher;
    QTimer m_wallpaperSettle;
    QTimer m_wallpaperCheck;
    QString m_wallpaperSource;
    QDateTime m_wallpaperStamp;
    qint64 m_wallpaperSize = -1;
    int m_wallpaperRetries = 0;

    DesktopLayout m_layout = DesktopLayout::Unknown;
    QUrl m_wallpaperUrl;
    QColor m_desktopColor;
    QString m_fitMode;
    bool m_attached = false;
};

}  // namespace lw::platform
