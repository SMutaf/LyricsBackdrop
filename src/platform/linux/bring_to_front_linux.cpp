#include "platform/bring_to_front.h"

#include <QWindow>

namespace lw::platform {

void bringToFront(QWindow& window) {
    window.raise();
    window.requestActivate();
}

}  // namespace lw::platform
