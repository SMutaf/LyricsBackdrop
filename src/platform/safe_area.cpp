#include "platform/safe_area.h"

#include <algorithm>

namespace lw::platform {

QMargins marginsKeptByTheShell(const QRect& screen, const QRect& usable) {
    if (!screen.isValid() || !usable.isValid()) {
        return {};
    }

    // A usable area that is not inside the screen is not an answer about
    // this screen, which happens while the displays are being rearranged.
    if (!screen.contains(usable)) {
        return {};
    }

    return QMargins(usable.left() - screen.left(),
                    usable.top() - screen.top(),
                    screen.right() - usable.right(),
                    screen.bottom() - usable.bottom());
}

QMargins widest(const QMargins& first, const QMargins& second) {
    return QMargins(std::max(first.left(), second.left()),
                    std::max(first.top(), second.top()),
                    std::max(first.right(), second.right()),
                    std::max(first.bottom(), second.bottom()));
}

QMargins roomToKeep(const QMargins& shell, const QMargins& icons, bool avoidIcons) {
    return avoidIcons ? widest(shell, icons) : shell;
}

}  // namespace lw::platform
