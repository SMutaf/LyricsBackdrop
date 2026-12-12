#include "platform/windows/windows_wallpaper_host.h"

#include "platform/windows/fullscreen_watcher.h"
#include "platform/windows/windows_shell_watcher.h"
#include "platform/windows/windows_wallpaper_reader.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QLoggingCategory>
#include <QSaveFile>
#include <QStandardPaths>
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

    // The wallpaper is read again once its file has been left alone for a
    // moment after changing, and looked at now and then in case it
    // changed with nothing said: Windows does not always say.
    m_wallpaperSettle.setSingleShot(true);
    m_wallpaperSettle.setInterval(kWallpaperSettleMs);
    connect(&m_wallpaperSettle, &QTimer::timeout, this, &WindowsWallpaperHost::readWallpaper);
    connect(&m_wallpaperWatcher, &QFileSystemWatcher::fileChanged, this, [this] {
        m_wallpaperSettle.start();
    });
    connect(&m_wallpaperWatcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        m_wallpaperSettle.start();
    });
    m_wallpaperCheck.setInterval(kWallpaperCheckMs);
    connect(&m_wallpaperCheck, &QTimer::timeout, this, &WindowsWallpaperHost::readWallpaper);
    m_wallpaperCheck.start();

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
    applyGeometry();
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
}

void WindowsWallpaperHost::readWallpaper() {
    const DesktopBackground background = readDesktopBackground();

    m_desktopColor = background.color;
    m_fitMode = background.fitMode;

    QUrl url;
    if (!background.imagePath.isEmpty()) {
        const QFileInfo info(background.imagePath);
        const QDateTime stamp = info.lastModified();
        const qint64 size = info.size();
        watchWallpaper(background.imagePath);

        // The same file as last time, not written since: nothing to do.
        // Windows keeps a slideshow's picture, and often a chosen one, in
        // the one file, so the name alone says nothing about the picture.
        if (background.imagePath == m_wallpaperSource && stamp == m_wallpaperStamp &&
            size == m_wallpaperSize && !m_wallpaperUrl.isEmpty()) {
            return;
        }

        const QString copy = snapshotOf(background.imagePath, stamp, size);
        if (copy.isEmpty()) {
            // Still being written. The picture already shown stays -- far
            // better than nothing -- until it can be read whole.
            if (m_wallpaperRetries < kWallpaperRetries) {
                ++m_wallpaperRetries;
                m_wallpaperSettle.start();
            } else {
                qCWarning(logHost) << "could not read the wallpaper" << background.imagePath;
            }
            return;
        }

        m_wallpaperRetries = 0;
        m_wallpaperSource = background.imagePath;
        m_wallpaperStamp = stamp;
        m_wallpaperSize = size;
        url = QUrl::fromLocalFile(copy);
    } else {
        m_wallpaperSource.clear();
        m_wallpaperSize = -1;
    }

    if (url == m_wallpaperUrl) {
        return;
    }

    const QString previous = m_wallpaperUrl.toLocalFile();
    m_wallpaperUrl = url;
    qCInfo(logHost) << "wallpaper:"
                    << (m_wallpaperUrl.isEmpty() ? QStringLiteral("a plain colour")
                                                 : m_wallpaperSource);
    emit wallpaperChanged();

    // The copy of the picture before is not needed once this one is shown.
    if (!previous.isEmpty() && previous != m_wallpaperUrl.toLocalFile()) {
        QFile::remove(previous);
    }
}

void WindowsWallpaperHost::watchWallpaper(const QString& path) {
    // The file, and the folder it is in, since a file written by being
    // replaced is no longer the file that was being watched.
    const QString folder = QFileInfo(path).absolutePath();
    const QStringList watched = m_wallpaperWatcher.files() + m_wallpaperWatcher.directories();
    QStringList stale;
    for (const QString& old : watched) {
        if (old != path && old != folder) {
            stale.append(old);
        }
    }
    if (!stale.isEmpty()) {
        m_wallpaperWatcher.removePaths(stale);
    }
    if (!m_wallpaperWatcher.files().contains(path) && QFileInfo::exists(path)) {
        m_wallpaperWatcher.addPath(path);
    }
    if (!m_wallpaperWatcher.directories().contains(folder)) {
        m_wallpaperWatcher.addPath(folder);
    }
}

QString WindowsWallpaperHost::snapshotOf(const QString& path,
                                         const QDateTime& stamp,
                                         qint64 size) const {
    QFile source(path);
    if (!source.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QByteArray bytes = source.readAll();
    source.close();

    // Written to while it was being read, or not all there: not whole.
    const QFileInfo after(path);
    if (bytes.size() != size || after.size() != size || after.lastModified() != stamp) {
        return {};
    }

    QBuffer buffer;
    buffer.setData(bytes);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    const QByteArray format = reader.format();
    if (format.isEmpty() || !reader.canRead() || reader.size().isEmpty()) {
        return {};
    }
    // A JPEG ends with a marker saying so, give or take some padding a
    // camera may leave after it; one without is cut short, still being
    // written, and would be drawn grey or black below the cut.
    if ((format == "jpeg" || format == "jpg") &&
        bytes.lastIndexOf(QByteArray("\xFF\xD9", 2)) < bytes.size() - 4096) {
        return {};
    }

    const QString folder =
        QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
            .filePath(QStringLiteral("wallpaper"));
    if (!QDir().mkpath(folder)) {
        return {};
    }
    const QString copy = QDir(folder).filePath(QStringLiteral("wallpaper-%1-%2.%3")
                                                   .arg(stamp.toMSecsSinceEpoch())
                                                   .arg(size)
                                                   .arg(QString::fromLatin1(format)));
    if (QFileInfo::exists(copy)) {
        return copy;
    }

    QSaveFile out(copy);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit()) {
        return {};
    }
    return copy;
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
    return lines.join(QLatin1Char('\n'));
}

}  // namespace lw::platform
