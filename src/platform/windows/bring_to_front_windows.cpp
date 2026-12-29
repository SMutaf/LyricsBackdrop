#include "platform/bring_to_front.h"

#include <QWindow>

#include <windows.h>

namespace lw::platform {

// Windows lets a program to the front only when the last click was on it. Here
// it often was not, though the user did ask: it was on a second copy, which
// passed the wish on and left, or on the installer, which has closed and given
// the front to the browser behind it. The window would open out of sight.
//
// The program in front may give the front away, and one that shares its input
// with that program counts as the same.
void bringToFront(QWindow& window) {
    window.raise();
    window.requestActivate();

    HWND const handle = reinterpret_cast<HWND>(window.winId());
    HWND const front = GetForegroundWindow();
    const DWORD ours = GetCurrentThreadId();

    // Not a window of Windows', as in the tests, or in front already.
    if (GetWindowThreadProcessId(handle, nullptr) != ours || front == handle) {
        return;
    }

    // One that does not answer would hold this one up with it.
    const DWORD theirs = front != nullptr ? GetWindowThreadProcessId(front, nullptr) : 0;
    const bool shared = theirs != 0 && theirs != ours && IsHungAppWindow(front) == FALSE &&
                        AttachThreadInput(ours, theirs, TRUE) != FALSE;

    BringWindowToTop(handle);
    SetForegroundWindow(handle);

    if (shared) {
        AttachThreadInput(ours, theirs, FALSE);
    }
}

}  // namespace lw::platform
