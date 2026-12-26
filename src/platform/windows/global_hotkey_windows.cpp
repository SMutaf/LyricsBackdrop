#include "platform/i_global_hotkey.h"

#include <QAbstractNativeEventFilter>
#include <QByteArray>
#include <QChar>
#include <QCoreApplication>
#include <QKeyCombination>
#include <QLoggingCategory>

#include <windows.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logHotkey, "lw.platform.hotkey")

// The number the first of them goes by. Each listener has its own, by which
// one key is told from another.
constexpr int kFirstHotkeyId = 0x4c57;

// Windows' own number for a key, or nothing for one it has no single key for.
[[nodiscard]] UINT virtualKeyOf(Qt::Key key) {
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24) {
        return VK_F1 + static_cast<UINT>(key - Qt::Key_F1);
    }

    switch (key) {
    case Qt::Key_Pause:
        return VK_PAUSE;
    case Qt::Key_ScrollLock:
        return VK_SCROLL;
    case Qt::Key_Insert:
        return VK_INSERT;
    case Qt::Key_Delete:
        return VK_DELETE;
    case Qt::Key_Home:
        return VK_HOME;
    case Qt::Key_End:
        return VK_END;
    case Qt::Key_PageUp:
        return VK_PRIOR;
    case Qt::Key_PageDown:
        return VK_NEXT;
    case Qt::Key_Left:
        return VK_LEFT;
    case Qt::Key_Right:
        return VK_RIGHT;
    case Qt::Key_Up:
        return VK_UP;
    case Qt::Key_Down:
        return VK_DOWN;
    case Qt::Key_Space:
        return VK_SPACE;
    default:
        break;
    }

    // A letter, a digit or a sign: where it is on this keyboard.
    if (key > 0x20 && key < 0xffff) {
        const SHORT found =
            VkKeyScanW(static_cast<wchar_t>(QChar(static_cast<char16_t>(key)).toLower().unicode()));
        if (found != -1) {
            return static_cast<UINT>(found & 0xff);
        }
    }
    return 0;
}

class WindowsGlobalHotkey final : public IGlobalHotkey, public QAbstractNativeEventFilter {
public:
    WindowsGlobalHotkey() {
        static int next = kFirstHotkeyId;
        m_id = next++;
        QCoreApplication::instance()->installNativeEventFilter(this);
    }

    ~WindowsGlobalHotkey() override {
        letGo();
        if (QCoreApplication* app = QCoreApplication::instance()) {
            app->removeNativeEventFilter(this);
        }
    }

    [[nodiscard]] bool setKey(const QKeySequence& key) override {
        letGo();
        if (key.isEmpty()) {
            return true;
        }

        const QKeyCombination wanted = key[0];
        const UINT code = virtualKeyOf(wanted.key());
        if (code == 0) {
            return false;
        }

        // Held down, it is still one press.
        UINT with = MOD_NOREPEAT;
        const Qt::KeyboardModifiers held = wanted.keyboardModifiers();
        with |= held.testFlag(Qt::ControlModifier) ? MOD_CONTROL : 0U;
        with |= held.testFlag(Qt::AltModifier) ? MOD_ALT : 0U;
        with |= held.testFlag(Qt::ShiftModifier) ? MOD_SHIFT : 0U;
        with |= held.testFlag(Qt::MetaModifier) ? MOD_WIN : 0U;

        m_held = RegisterHotKey(nullptr, m_id, with, code) != FALSE;
        if (!m_held) {
            qCInfo(logHotkey) << "another application has" << key.toString();
        }
        return m_held;
    }

    bool nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) override {
        Q_UNUSED(result)

        if (eventType != "windows_generic_MSG" && eventType != "windows_dispatcher_MSG") {
            return false;
        }

        const auto* heard = static_cast<const MSG*>(message);
        if (heard->message != WM_HOTKEY || heard->wParam != static_cast<WPARAM>(m_id)) {
            return false;
        }

        emit pressed();
        return true;
    }

private:
    void letGo() {
        if (m_held) {
            UnregisterHotKey(nullptr, m_id);
            m_held = false;
        }
    }

    int m_id = 0;
    bool m_held = false;
};

}  // namespace

std::unique_ptr<IGlobalHotkey> createGlobalHotkey() {
    return std::make_unique<WindowsGlobalHotkey>();
}

void keepDisplayAwake(bool awake) {
    SetThreadExecutionState(awake ? ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED
                                  : ES_CONTINUOUS);
}

}  // namespace lw::platform
