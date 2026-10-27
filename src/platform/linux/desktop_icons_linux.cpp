#include "platform/i_desktop_icons.h"

namespace lw::platform {

// The desktop's icons are the shell's business here, and on this desktop the
// lyrics are a wallpaper the shell draws rather than a window of ours. There
// is nothing to read and nothing to draw them over.
std::unique_ptr<IDesktopIcons> createDesktopIcons() {
    return nullptr;
}

}  // namespace lw::platform
