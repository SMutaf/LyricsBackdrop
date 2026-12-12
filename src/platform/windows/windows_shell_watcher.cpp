#include "platform/windows/windows_shell_watcher.h"

#include <QLoggingCategory>
#include <QString>

#include <windows.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logShell, "lw.platform.shell")

constexpr const wchar_t* kWindowClassName = L"LyricsWallpaperShellWatcher";

}  // namespace

// The hidden window and its message handling. Every message below arrives on
// the thread that created the window, which is the thread Qt runs its event
// loop on, so the signals are emitted straight from the handler.
class WindowsShellWatcher::Impl {
public:
    explicit Impl(WindowsShellWatcher& owner) : m_owner(owner) {
        // Registered once per process. A second attempt is not an error.
        WNDCLASSEXW windowClass{};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.lpfnWndProc = &Impl::windowProcedure;
        windowClass.hInstance = GetModuleHandleW(nullptr);
        windowClass.lpszClassName = kWindowClassName;
        RegisterClassExW(&windowClass);

        m_taskbarCreatedMessage = RegisterWindowMessageW(L"TaskbarCreated");

        // Not a message-only window: those are cheaper but receive no
        // broadcasts, and a broadcast is exactly what an Explorer restart is.
        m_window = CreateWindowExW(0,
                                   kWindowClassName,
                                   L"lyrics-wallpaper shell watcher",
                                   WS_POPUP,
                                   0,
                                   0,
                                   0,
                                   0,
                                   nullptr,
                                   nullptr,
                                   GetModuleHandleW(nullptr),
                                   this);
        if (m_window == nullptr) {
            qCWarning(logShell) << "could not create the watcher window;"
                                << "Explorer restarts will not be noticed";
            return;
        }

        SetWindowLongPtrW(m_window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    }

    ~Impl() {
        if (m_window != nullptr) {
            SetWindowLongPtrW(m_window, GWLP_USERDATA, 0);
            DestroyWindow(m_window);
        }
    }

    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;
    Impl(Impl&&) = delete;
    Impl& operator=(Impl&&) = delete;

    [[nodiscard]] bool isListening() const {
        return m_window != nullptr;
    }

private:
    static LRESULT CALLBACK windowProcedure(HWND window,
                                            UINT message,
                                            WPARAM wParam,
                                            LPARAM lParam) {
        auto* self = reinterpret_cast<Impl*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (self != nullptr && self->handle(message, wParam, lParam)) {
            return 0;
        }

        return DefWindowProcW(window, message, wParam, lParam);
    }

    [[nodiscard]] bool handle(UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == m_taskbarCreatedMessage && m_taskbarCreatedMessage != 0) {
            // Explorer announces its return by recreating the taskbar. Every
            // window it owned, including the one the view was living in, no
            // longer exists.
            qCInfo(logShell) << "Explorer restarted";
            emit m_owner.explorerRestarted();
            return true;
        }

        switch (message) {
        case WM_SETTINGCHANGE:
            if (wParam == SPI_SETDESKWALLPAPER) {
                qCInfo(logShell) << "the wallpaper changed";
                emit m_owner.wallpaperChanged();
                return true;
            }
            // The Settings app changes the wallpaper without saying so in
            // as many words, and says only that something about the
            // desktop changed. Looking costs little: the file is only read
            // again if it was written.
            emit m_owner.wallpaperChanged();
            return false;

        case WM_DISPLAYCHANGE:
        case WM_DPICHANGED:
            emit m_owner.displaysChanged();
            return true;

        case WM_POWERBROADCAST:
            // Only a resume is interesting. Going to sleep needs nothing
            // doing: nothing runs while the machine is asleep.
            if (wParam == PBT_APMRESUMEAUTOMATIC || wParam == PBT_APMRESUMESUSPEND) {
                qCInfo(logShell) << "the machine woke from sleep";
                emit m_owner.systemResumed();
            }
            return false;

        case WM_THEMECHANGED:
            // A theme carries a wallpaper with it, and the setting change
            // that would otherwise say so does not always follow.
            emit m_owner.wallpaperChanged();
            return true;

        default:
            break;
        }

        Q_UNUSED(lParam)
        return false;
    }

    WindowsShellWatcher& m_owner;
    HWND m_window = nullptr;
    UINT m_taskbarCreatedMessage = 0;
};

WindowsShellWatcher::WindowsShellWatcher(QObject* parent)
    : QObject(parent), m_impl(std::make_unique<Impl>(*this)) {}

WindowsShellWatcher::~WindowsShellWatcher() = default;

bool WindowsShellWatcher::isListening() const {
    return m_impl->isListening();
}

}  // namespace lw::platform
