#include "platform/windows/fullscreen_watcher.h"

#include <QLoggingCategory>
#include <QString>

#include <array>
#include <dwmapi.h>
#include <windows.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logFullscreen, "lw.platform.fullscreen")

[[nodiscard]] QString classOf(HWND window) {
    std::array<wchar_t, 64> className{};
    if (GetClassNameW(window, className.data(), static_cast<int>(className.size())) == 0) {
        return {};
    }
    return QString::fromWCharArray(className.data());
}

// The desktop itself. In front, it is being looked at, whatever is open.
[[nodiscard]] bool isDesktop(const QString& name) {
    return name == QStringLiteral("Progman") || name == QStringLiteral("WorkerW") ||
           name == QStringLiteral("WindowsDashboard");
}

[[nodiscard]] DWORD processOf(HWND window) {
    DWORD processId = 0;
    GetWindowThreadProcessId(window, &processId);
    return processId;
}

// Whether the desktop could show through or around a window that says it is
// maximised: one on another virtual desktop, or one that can be seen through.
[[nodiscard]] bool hidesNothing(HWND window) {
    if (IsWindowVisible(window) == FALSE || IsIconic(window) != FALSE) {
        return true;
    }

    DWORD cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) &&
        cloaked != 0) {
        return true;
    }

    const LONG_PTR style = GetWindowLongPtrW(window, GWL_EXSTYLE);
    if ((style & WS_EX_TRANSPARENT) != 0) {
        return true;
    }
    if ((style & WS_EX_LAYERED) == 0) {
        return false;
    }

    // Seen through as far as anybody can tell, unless it says it is solid.
    BYTE alpha = 0;
    DWORD flags = 0;
    return GetLayeredWindowAttributes(window, nullptr, &alpha, &flags) == FALSE ||
           (flags & LWA_COLORKEY) != 0 || ((flags & LWA_ALPHA) != 0 && alpha < 255);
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
        m_screenTaken = !m_desktopVisible && m_cover == nullptr;
        watchCover();
    }

    ~Impl() {
        s_instance = nullptr;

        unwatchCover();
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

    void setCountsMaximised(bool counts) {
        if (m_countsMaximised == counts) {
            return;
        }

        m_countsMaximised = counts;
        update();
    }

    [[nodiscard]] bool isDesktopVisible() const {
        return m_desktopVisible;
    }

    [[nodiscard]] bool isScreenTaken() const {
        return m_screenTaken;
    }

    void update() {
        const bool visible = evaluate();
        const bool taken = !visible && m_cover == nullptr;
        watchCover();
        if (visible == m_desktopVisible && taken == m_screenTaken) {
            return;
        }

        m_desktopVisible = visible;
        m_screenTaken = taken;
        qCInfo(logFullscreen) << (visible ? "the desktop is visible again"
                                  : taken ? "something has the whole screen"
                                          : "a maximised window is covering the desktop");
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

    // Follows the maximised window that covers the desktop while there is one.
    // It can go without the foreground changing: closed from the taskbar with
    // another in front of it, or sent to another virtual desktop.
    void watchCover() {
        if (m_cover == m_watchedCover) {
            return;
        }

        unwatchCover();
        m_watchedCover = m_cover;
        if (m_cover == nullptr) {
            return;
        }

        DWORD processId = 0;
        const DWORD threadId = GetWindowThreadProcessId(m_cover, &processId);
        if (threadId == 0) {
            return;
        }

        constexpr std::array<std::array<DWORD, 2>, 3> kEvents{{
            {EVENT_OBJECT_DESTROY, EVENT_OBJECT_HIDE},
            {EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE},
            {EVENT_OBJECT_CLOAKED, EVENT_OBJECT_CLOAKED},
        }};
        for (std::size_t i = 0; i < kEvents.size(); ++i) {
            m_coverHooks[i] = SetWinEventHook(kEvents[i][0],
                                              kEvents[i][1],
                                              nullptr,
                                              &Impl::handleEvent,
                                              processId,
                                              threadId,
                                              WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
        }
    }

    void unwatchCover() {
        for (HWINEVENTHOOK& hook : m_coverHooks) {
            if (hook != nullptr) {
                UnhookWinEvent(hook);
                hook = nullptr;
            }
        }
        m_watchedCover = nullptr;
    }

    // Whether the desktop can be seen, noting the window that hides it.
    [[nodiscard]] bool evaluate() {
        m_cover = nullptr;

        const HWND foreground = GetForegroundWindow();
        if (foreground != nullptr) {
            const QString name = classOf(foreground);
            if (isDesktop(name)) {
                return true;
            }
            if (!isShellPanel(reinterpret_cast<quintptr>(foreground)) &&
                fillsTheScreen(foreground)) {
                return false;
            }
        }

        m_cover = m_countsMaximised ? maximisedOver(m_monitorRect) : nullptr;
        return m_cover == nullptr;
    }

    [[nodiscard]] bool fillsTheScreen(HWND window) const {
        RECT windowRect{};
        if (IsIconic(window) != FALSE || GetWindowRect(window, &windowRect) == FALSE) {
            return false;
        }

        const QRect monitor = m_monitorRect.isValid() ? m_monitorRect : monitorOf(window);
        return monitor.isValid() && toRect(windowRect).contains(monitor);
    }

    // A window that takes everything but the taskbar, in front or behind
    // another: what is over it hides no less.
    [[nodiscard]] static HWND maximisedOver(const QRect& screen) {
        const RECT asked{screen.left(), screen.top(), screen.right() + 1, screen.bottom() + 1};
        HMONITOR const monitor =
            screen.isValid() ? MonitorFromRect(&asked, MONITOR_DEFAULTTONULL) : nullptr;

        MONITORINFO info{};
        info.cbSize = sizeof(info);
        if (monitor == nullptr || GetMonitorInfoW(monitor, &info) == FALSE) {
            return nullptr;
        }

        struct Search {
            QRect room;
            HWND found = nullptr;
        } search{toRect(info.rcWork)};

        EnumWindows(
            [](HWND window, LPARAM parameter) -> BOOL {
                if (IsZoomed(window) == FALSE) {
                    return TRUE;
                }

                // Its own window is watched by the application itself.
                Search& search = *reinterpret_cast<Search*>(parameter);
                RECT rect{};
                if (processOf(window) == GetCurrentProcessId() || hidesNothing(window) ||
                    GetWindowRect(window, &rect) == FALSE || !toRect(rect).contains(search.room)) {
                    return TRUE;
                }

                search.found = window;
                return FALSE;
            },
            reinterpret_cast<LPARAM>(&search));
        return search.found;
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

    // The maximised window that covers the desktop, and the one watched.
    HWND m_cover = nullptr;
    HWND m_watchedCover = nullptr;
    std::array<HWINEVENTHOOK, 3> m_coverHooks{};

    QRect m_monitorRect;
    bool m_countsMaximised = false;
    bool m_desktopVisible = true;
    bool m_screenTaken = false;
};

FullscreenWatcher::Impl* FullscreenWatcher::Impl::s_instance = nullptr;

FullscreenWatcher::FullscreenWatcher(QObject* parent)
    : QObject(parent), m_impl(std::make_unique<Impl>(*this)) {}

FullscreenWatcher::~FullscreenWatcher() = default;

void FullscreenWatcher::setMonitorRect(const QRect& rect) {
    m_impl->setMonitorRect(rect);
}

bool FullscreenWatcher::isShellPanel(quintptr handle) {
    HWND const window = reinterpret_cast<HWND>(handle);
    const QString name = classOf(window);
    if (name == QStringLiteral("Shell_TrayWnd") ||
        name == QStringLiteral("Shell_SecondaryTrayWnd")) {
        return true;
    }

    // File Explorer runs in the shell's process as well, but its windows are
    // a program's, and say so.
    return (GetWindowLongPtrW(window, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) != 0 &&
           processOf(window) == processOf(GetShellWindow());
}

QRect FullscreenWatcher::monitorRect() const {
    return m_impl->monitorRect();
}

void FullscreenWatcher::setCountsMaximised(bool counts) {
    m_impl->setCountsMaximised(counts);
}

bool FullscreenWatcher::isDesktopVisible() const {
    return m_impl->isDesktopVisible();
}

bool FullscreenWatcher::isScreenTaken() const {
    return m_impl->isScreenTaken();
}

void FullscreenWatcher::reevaluate() {
    m_impl->update();
}

}  // namespace lw::platform
