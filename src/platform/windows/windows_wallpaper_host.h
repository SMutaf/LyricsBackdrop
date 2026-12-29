#pragma once

#include "platform/i_wallpaper_host.h"
#include "platform/windows/desktop_hierarchy.h"

#include <QAbstractNativeEventFilter>
#include <QByteArray>
#include <QColor>
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QString>
#include <QTimer>
#include <QUrl>

#include <functional>
#include <memory>

class QScreen;
class QWindow;

namespace lw::platform {

class FullscreenWatcher;
class WindowsShellWatcher;

// Puts the view between the wallpaper and the desktop icons on Windows.
//
// The placing itself is one call; everything else here is keeping it placed.
// Explorer throws away the window the view lives in whenever the wallpaper
// changes, and when it is restarted, by a crash or by hand. Windows destroys
// what was inside along with it, so the view's own window is gone too, and a
// new one has to find its way back in without the user doing anything. That
// is what most of this class is for.
class WindowsWallpaperHost final : public IWallpaperHost, private QAbstractNativeEventFilter {
    Q_OBJECT

public:
    // Explorer needs a moment to rebuild its windows after a restart before
    // there is anything to attach to.
    static constexpr int kReattachDelayMs = 1200;

    // After a change of wallpaper there is less to wait for. Explorer itself
    // takes about a second to answer while it is showing the new picture.
    static constexpr int kRenewDelayMs = 120;

    // How many times to look again for a proper place behind the icons
    // before making do with one that may be in front of them.
    static constexpr int kPatience = 5;

    // How long the wallpaper's file has to have been left alone before it
    // is read: Windows writes a new picture over the old one in place.
    static constexpr int kWallpaperSettleMs = 700;
    // How often to try again to read a picture that was still being
    // written, and how many times before giving up until the next change.
    static constexpr int kWallpaperRetries = 12;
    // And how often to look whether it changed with nothing said, which a
    // slideshow and the Settings app both do.
    static constexpr int kWallpaperCheckMs = 15000;

    // What finds the window to live in. The tests hand in one of their own,
    // so that they can take that window away.
    using FindDesktop = std::function<DesktopHost()>;

    explicit WindowsWallpaperHost(QObject* parent = nullptr);
    explicit WindowsWallpaperHost(FindDesktop findDesktop, QObject* parent = nullptr);
    ~WindowsWallpaperHost() override;

    [[nodiscard]] bool attach(QWindow* window) override;
    void detach() override;
    [[nodiscard]] bool isAttached() const override;

    void setTargetScreen(QScreen* screen) override;
    [[nodiscard]] QRect targetGeometry() const override;

    [[nodiscard]] QUrl wallpaperImageUrl() const override;
    [[nodiscard]] QColor desktopColor() const override;

    [[nodiscard]] bool isDesktopVisible() const override;
    [[nodiscard]] bool isScreenTaken() const override;
    void setPausesBehindWindows(bool pauses) override;

    [[nodiscard]] QString diagnostics() const override;

    // How the desktop turned out to be arranged, for the diagnostics tool.
    [[nodiscard]] DesktopLayout layout() const;

private:
    void readWallpaper();
    void watchWallpaper(const QString& path);
    [[nodiscard]] QString snapshotOf(const QString& path, const QDateTime& stamp, qint64 size) const;

    [[nodiscard]] QScreen* targetScreen() const;
    // The same screen as targetGeometry(), in real pixels, which are the only
    // ones Windows knows. Qt counts in larger ones where Windows is set to
    // show everything larger, and there are fewer of those.
    [[nodiscard]] QRect pixelGeometry() const;
    void applyGeometry();
    // Hears of the screen being changed from Qt as well as from Windows: Qt
    // learns of it a little later, and the view is laid out by what Qt knows.
    void followScreen();
    void refit();
    void onExplorerRestarted();
    void reattach();

    [[nodiscard]] bool place(const DesktopHost& desktop);
    // Sees the view's window being destroyed, as it happens.
    bool nativeEventFilter(const QByteArray& type, void* message, qintptr* result) override;
    // Looks whether the view is still where it was put, in case it went
    // without being seen to.
    void checkPlace();
    void setAttached(bool attached);

    FindDesktop m_findDesktop;

    QPointer<QWindow> m_window;
    QPointer<QScreen> m_screen;

    std::unique_ptr<WindowsShellWatcher> m_shellWatcher;
    std::unique_ptr<FullscreenWatcher> m_fullscreenWatcher;

    // The view's window and the one it was put in, as Windows knows them.
    // Only ever compared: either may have been destroyed.
    HWND m_handle = nullptr;
    HWND m_parent = nullptr;

    QMetaObject::Connection m_screenGeometry;
    QMetaObject::Connection m_screenScale;
    QTimer m_refitTimer;
    // How large the screen was by Qt's count when the view was last laid out.
    QSize m_room;

    QTimer m_reattachTimer;
    int m_waits = 0;
    bool m_showAgain = false;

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
