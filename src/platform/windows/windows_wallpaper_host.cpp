#include "platform/windows/windows_wallpaper_host.h"

#include "platform/safe_area.h"
#include "platform/windows/desktop_icon_area.h"
#include "platform/windows/fullscreen_watcher.h"
#include "platform/windows/windows_shell_watcher.h"
#include "platform/windows/windows_wallpaper_reader.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QScreen>
#include <QStringList>
#include <QWindow>

#include <windows.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logHost, "lw.platform.wallpaperhost")

[[nodiscard]] HWND handleOf(QWindow* window) {
    if (window == nullptr) {
        return nullptr;
    }

    // Forces the window to exist natively, which it does not until it is
    // created or shown.
    return reinterpret_cast<HWND>(window->winId());
}

}  // namespace

WindowsWallpaperHost::WindowsWallpaperHost(QObject* parent)
    : IWallpaperHost(parent), m_shellWatcher(std::make_unique<WindowsShellWatcher>()),
      m_fullscreenWatcher(std::make_unique<FullscreenWatcher>()) {
    m_reattachTimer.setSingleShot(true);
    m_reattachTimer.setInterval(kReattachDelayMs);
    connect(&m_reattachTimer, &QTimer::timeout, this, &WindowsWallpaperHost::reattach);

    connect(m_shellWatcher.get(),
            &WindowsShellWatcher::explorerRestarted,
            this,
            &WindowsWallpaperHost::onExplorerRestarted);
    connect(m_shellWatcher.get(),
            &WindowsShellWatcher::wallpaperChanged,
            this,
            &WindowsWallpaperHost::readWallpaper);
    connect(m_shellWatcher.get(), &WindowsShellWatcher::displaysChanged, this, [this] {
        applyGeometry();
    });
    connect(m_shellWatcher.get(),
            &WindowsShellWatcher::systemResumed,
            this,
            &IWallpaperHost::systemResumed);

    connect(m_fullscreenWatcher.get(),
            &FullscreenWatcher::desktopVisibleChanged,
            this,
            &IWallpaperHost::desktopVisibleChanged);

    readWallpaper();
    watchTheWorkArea();
    measureSafeArea();
}

WindowsWallpaperHost::~WindowsWallpaperHost() {
    detach();
}

bool WindowsWallpaperHost::attach(QWindow* window) {
    if (window == nullptr) {
        return false;
    }

    m_window = window;

    HWND handle = handleOf(window);
    if (handle == nullptr) {
        qCWarning(logHost) << "the window has no native handle yet";
        return false;
    }

    const DesktopHost host = findDesktopHost();
    m_layout = host.layout;
    if (!host.isValid()) {
        setAttached(false);
        return false;
    }

    // Never in the task switcher or on the taskbar: this is scenery, not a
    // window anybody switches to. NOACTIVATE keeps a click on the desktop
    // from pulling it in front of the icons.
    const LONG_PTR extendedStyle = GetWindowLongPtrW(handle, GWL_EXSTYLE);
    SetWindowLongPtrW(handle,
                      GWL_EXSTYLE,
                      (extendedStyle | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW) &
                          ~static_cast<LONG_PTR>(WS_EX_APPWINDOW));

    if (SetParent(handle, host.host) == nullptr) {
        qCWarning(logHost) << "could not move the view onto the desktop";
        setAttached(false);
        return false;
    }

    applyGeometry();

    qCInfo(logHost) << "attached to the desktop:" << describeLayout(m_layout);
    setAttached(true);
    return true;
}

void WindowsWallpaperHost::detach() {
    m_reattachTimer.stop();

    HWND handle = handleOf(m_window);
    if (handle != nullptr && m_attached) {
        // Back to being an ordinary window, so closing down does not leave
        // something of ours inside Explorer.
        SetParent(handle, nullptr);
    }

    setAttached(false);
}

bool WindowsWallpaperHost::isAttached() const {
    return m_attached;
}

void WindowsWallpaperHost::setAttached(bool attached) {
    if (m_attached == attached) {
        return;
    }

    m_attached = attached;
    emit attachedChanged(m_attached);
}

void WindowsWallpaperHost::onExplorerRestarted() {
    // The window the view was living in no longer exists, so the view is
    // parented to nothing and is not on screen at all.
    setAttached(false);

    // Explorer needs a moment to rebuild its windows before there is anything
    // to attach to.
    m_reattachTimer.start();
}

void WindowsWallpaperHost::reattach() {
    if (m_window.isNull()) {
        return;
    }

    if (!attach(m_window)) {
        // Explorer is still settling. Trying again costs a message, and
        // giving up would leave the user with nothing until they restarted
        // the application.
        qCInfo(logHost) << "the desktop is not ready yet; trying again";
        m_reattachTimer.start();
        return;
    }

    readWallpaper();
}

void WindowsWallpaperHost::setTargetScreen(QScreen* screen) {
    if (m_screen == screen) {
        return;
    }

    m_screen = screen;
    watchTheWorkArea();
    applyGeometry();
}

// The taskbar can be moved, resized or set to hide itself while the
// application is running, and each of those changes the room the lyrics have
// without changing anything else.
void WindowsWallpaperHost::watchTheWorkArea() {
    disconnect(m_workAreaConnection);

    const QScreen* screen = m_screen.isNull() ? QGuiApplication::primaryScreen() : m_screen.data();
    if (screen == nullptr) {
        return;
    }

    m_workAreaConnection =
        connect(screen, &QScreen::availableGeometryChanged, this, [this] { measureSafeArea(); });
}

QRect WindowsWallpaperHost::targetGeometry() const {
    const QScreen* screen = m_screen.isNull() ? QGuiApplication::primaryScreen() : m_screen.data();
    return screen != nullptr ? screen->geometry() : QRect{};
}

void WindowsWallpaperHost::applyGeometry() {
    const QRect geometry = targetGeometry();
    if (!geometry.isValid()) {
        return;
    }

    m_fullscreenWatcher->setMonitorRect(geometry);

    HWND handle = handleOf(m_window);
    if (handle == nullptr) {
        return;
    }

    // The window now lives inside one of Explorer's, whose origin is the top
    // left of the whole arrangement of monitors rather than of this one. A
    // screen to the left of the primary one has negative coordinates, and
    // placing a child window by them would put it off the parent entirely.
    QPoint origin = geometry.topLeft();
    if (const QScreen* primary = QGuiApplication::primaryScreen()) {
        Q_UNUSED(primary)
        origin -= QPoint(GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN));
    }

    SetWindowPos(handle,
                 nullptr,
                 origin.x(),
                 origin.y(),
                 geometry.width(),
                 geometry.height(),
                 SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW);

    emit targetGeometryChanged();

    // The icons are laid out against the same screen, so a screen that has
    // just changed is also a reason to measure them again.
    measureSafeArea();
}

// Measured on starting and whenever the window is placed, which covers
// everything that can move the icons: the screen changed, the displays were
// rearranged, Explorer restarted. There is no notification for an icon being added, and watching
// for one would mean asking over and over, which is exactly what this
// application does not do.
void WindowsWallpaperHost::measureSafeArea() {
    const QMargins icons = measureDesktopIconArea(targetGeometry()).margins();

    // The taskbar is drawn in front of the wallpaper, so anything the lyrics
    // put under it is put where nobody can read it. The icons are a separate
    // answer because they are in front of the wallpaper too, and yet the
    // user is allowed to decide the words may go behind them.
    QMargins shell;
    const QScreen* screen = m_screen.isNull() ? QGuiApplication::primaryScreen() : m_screen.data();
    if (screen != nullptr) {
        shell = marginsKeptByTheShell(screen->geometry(), screen->availableGeometry());
    }

    if (m_safeArea == shell && m_iconArea == icons) {
        return;
    }

    m_safeArea = shell;
    m_iconArea = icons;

    qCInfo(logHost) << "keeping clear: shell" << m_safeArea << "icons" << m_iconArea;

    emit safeAreaChanged();
}

QMargins WindowsWallpaperHost::safeAreaMargins() const {
    return m_safeArea;
}

QMargins WindowsWallpaperHost::iconAreaMargins() const {
    return m_iconArea;
}

void WindowsWallpaperHost::readWallpaper() {
    const DesktopBackground background = readDesktopBackground();

    m_desktopColor = background.color;
    m_fitMode = background.fitMode;

    const QUrl url =
        background.imagePath.isEmpty() ? QUrl{} : QUrl::fromLocalFile(background.imagePath);
    if (url == m_wallpaperUrl) {
        return;
    }

    m_wallpaperUrl = url;
    qCInfo(logHost) << "wallpaper:"
                    << (m_wallpaperUrl.isEmpty() ? QStringLiteral("a plain colour")
                                                 : m_wallpaperUrl.toLocalFile());
    emit wallpaperChanged();
}

QUrl WindowsWallpaperHost::wallpaperImageUrl() const {
    return m_wallpaperUrl;
}

QColor WindowsWallpaperHost::desktopColor() const {
    return m_desktopColor;
}

bool WindowsWallpaperHost::isDesktopVisible() const {
    return m_fullscreenWatcher->isDesktopVisible();
}

DesktopLayout WindowsWallpaperHost::layout() const {
    return m_layout;
}

QString WindowsWallpaperHost::diagnostics() const {
    QStringList lines;
    lines.append(QStringLiteral("desktop layout: %1")
                     .arg(m_layout == DesktopLayout::Unknown && !m_attached
                              ? QStringLiteral("not looked for yet")
                              : describeLayout(m_layout)));
    lines.append(QStringLiteral("attached: %1")
                     .arg(m_attached ? QStringLiteral("yes") : QStringLiteral("no")));
    lines.append(QStringLiteral("shell messages: %1")
                     .arg(m_shellWatcher->isListening() ? QStringLiteral("listening")
                                                        : QStringLiteral("unavailable")));
    lines.append(QStringLiteral("target geometry: %1x%2 at %3,%4")
                     .arg(targetGeometry().width())
                     .arg(targetGeometry().height())
                     .arg(targetGeometry().x())
                     .arg(targetGeometry().y()));
    lines.append(QStringLiteral("wallpaper: %1")
                     .arg(m_wallpaperUrl.isEmpty() ? QStringLiteral("(a plain colour)")
                                                   : m_wallpaperUrl.toLocalFile()));
    lines.append(QStringLiteral("wallpaper fit: %1").arg(m_fitMode));
    lines.append(QStringLiteral("desktop colour: %1").arg(m_desktopColor.name()));
    lines.append(QStringLiteral("desktop visible: %1")
                     .arg(isDesktopVisible() ? QStringLiteral("yes") : QStringLiteral("no")));
    lines.append(QStringLiteral("kept clear for icons: %1 px on the left").arg(m_safeArea.left()));
    return lines.join(QLatin1Char('\n'));
}

}  // namespace lw::platform
