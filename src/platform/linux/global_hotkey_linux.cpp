#include "platform/i_global_hotkey.h"

namespace lw::platform {

// On Wayland an application hears only the keys pressed in its own windows,
// which is by design; the desktop's own shortcut settings are where a key is
// given to one. The screens are reached from the tray and the window there.
std::unique_ptr<IGlobalHotkey> createGlobalHotkey() {
    return nullptr;
}

// Left to the desktop, which already keeps the display on while a player it
// knows of is playing.
void keepDisplayAwake(bool awake) {
    Q_UNUSED(awake)
}

}  // namespace lw::platform
