#include "platform/windows/fullscreen_watcher.h"

#include <QLoggingCategory>
#include <QString>

#include <array>
#include <windows.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logFullscreen, "lw.platform.fullscreen")

// Windows the shell owns. One of these in front means the desktop is being
// looked at, not covered.
[[nodiscard]] bool isShellWindow(HWND window) {
    std::array<wchar_t, 64> className{};
    if (GetClassNameW(window, className.data(), static_cast<int>(className.size())) == 0) {
        return false;
    }

    const QString name = QString::fromWCharArray(className.data());
    return name == QStringLiteral("Progman") || name == QStringLiteral("WorkerW") ||
           name == QStringLiteral("Shell_TrayWnd") ||
           name == QStringLiteral("Shell_SecondaryTrayWnd") ||
           name == QStringLiteral("WindowsDashboard");
}

[[nodiscard]] QRect toRect(const RECT& rect) {
    return QRect(QPoint(rect.left, rect.top), QPoint(rect.right - 1, rect.bottom - 1));
}

}  // namespace

class FullscreenWatcher::Impl {
public:
    explicit Impl(FullscreenWatcher& owner) : m_owner(owner) {
        // A change of foreground window, anywhere. This is the usual way a
        // game or a video arrives.
        m_foregroundHook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND,
                                           EVENT_SYSTEM_FOREGROUND,
                                           nullptr,
                                           &Impl::handleEvent,
                                           0,
                                           0,
                                           WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
        if (m_foregroundHook == nullptr) {
            qCWarning(logFullscreen) << "could not watch for foreground changes";
        }

        s_instance = this;
        retargetLocationHook();
        m_desktopVisible = evaluate();
    }

    ~Impl() {
        s_instance = nullptr;

        if (m_locationHook != nullptr) {
            UnhookWinEvent(m_locationHook);
        }
        if (m_foregroundHook != nullptr) {
            UnhookWinEvent(m_foregroundHook);
        }
    }

    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;
    Impl(Impl&&) = delete;
    Impl& operator=(Impl&&) = delete;

    void setMonitorRect(const QRect& rect) {
        if (m_monitorRect == rect) {
            return;
        }

        m_monitorRect = rect;
        update();
    }

    [[nodiscard]] QRect monitorRect() const {
        return m_monitorRect;
    }

    [[nodiscard]] bool isDesktopVisible() const {
        return m_desktopVisible;
    }

    void update() {
        const bool visible = evaluate();
        if (visible == m_desktopVisible) {
            return;
        }

        m_desktopVisible = visible;
        qCInfo(logFullscreen) << (visible ? "the desktop is visible again"
                                          : "something is covering the desktop");
        emit m_owner.desktopVisibleChanged(m_desktopVisible);
    }

private:
    // Hooks are a process-wide callback with no room for a pointer of our
    // own, so the one watcher a process has is reached through this.
    static Impl* s_instance;

    static void CALLBACK handleEvent(HWINEVENTHOOK /*hook*/,
                                     DWORD event,
                                     HWND window,
                                     LONG objectId,
                                     LONG /*childId*/,
                                     DWORD /*thread*/,
                                     DWORD /*time*/) {
        if (s_instance == nullptr || window == nullptr) {
            return;
        }

        // Only the window itself, not the controls inside it.
        if (objectId != OBJID_WINDOW) {
            return;
        }

        if (event == EVENT_SYSTEM_FOREGROUND) {
            s_instance->retargetLocationHook();
        }

        s_instance->update();
    }

    // Follows the foreground window, so a window that fills the screen
    // without ever losing focus is noticed too. Watching every window would
    // mean a callback for every pixel of every drag on the machine.
    void retargetLocationHook() {
        const HWND foreground = GetForegroundWindow();
        DWORD processId = 0;
        const DWORD threadId =
            foreground != nullptr ? GetWindowThreadProcessId(foreground, &processId) : 0;

        if (threadId == m_watchedThread) {
            return;
        }

        if (m_locationHook != nullptr) {
            UnhookWinEvent(m_locationHook);
            m_locationHook = nullptr;
        }

        m_watchedThread = threadId;
        if (threadId == 0) {
            return;
        }

        m_locationHook = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE,
                                         EVENT_OBJECT_LOCATIONCHANGE,
                                         nullptr,
                                         &Impl::handleEvent,
                                         processId,
                                         threadId,
                                         WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    }

    [[nodiscard]] bool evaluate() const {
        const HWND foreground = GetForegroundWindow();
        if (foreground == nullptr) {
            return true;
        }

        if (isShellWindow(foreground)) {
            // The desktop itself, or the taskbar, is in front.
            return true;
        }

        if (IsIconic(foreground) != FALSE) {
            return true;
        }

        RECT windowRect{};
        if (GetWindowRect(foreground, &windowRect) == FALSE) {
            return true;
        }

        const QRect monitor = m_monitorRect.isValid() ? m_monitorRect : monitorOf(foreground);
        if (!monitor.isValid()) {
            return true;
        }

        // Covered only when the window takes the whole monitor. A merely
        // maximised window leaves the taskbar, and so does not cover it.
        return !toRect(windowRect).contains(monitor);
    }

    [[nodiscard]] static QRect monitorOf(HWND window) {
        HMONITOR monitor = MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST);
        if (monitor == nullptr) {
            return {};
        }

        MONITORINFO info{};
        info.cbSize = sizeof(info);
        if (GetMonitorInfoW(monitor, &info) == FALSE) {
            return {};
        }

        return toRect(info.rcMonitor);
    }

    FullscreenWatcher& m_owner;

    HWINEVENTHOOK m_foregroundHook = nullptr;
    HWINEVENTHOOK m_locationHook = nullptr;
    DWORD m_watchedThread = 0;

    QRect m_monitorRect;
    bool m_desktopVisible = true;
};

FullscreenWatcher::Impl* FullscreenWatcher::Impl::s_instance = nullptr;

FullscreenWatcher::FullscreenWatcher(QObject* parent)
    : QObject(parent), m_impl(std::make_unique<Impl>(*this)) {}

FullscreenWatcher::~FullscreenWatcher() = default;

void FullscreenWatcher::setMonitorRect(const QRect& rect) {
    m_impl->setMonitorRect(rect);
}

QRect FullscreenWatcher::monitorRect() const {
    return m_impl->monitorRect();
}

bool FullscreenWatcher::isDesktopVisible() const {
    return m_impl->isDesktopVisible();
}

void FullscreenWatcher::reevaluate() {
    m_impl->update();
}

}  // namespace lw::platform
