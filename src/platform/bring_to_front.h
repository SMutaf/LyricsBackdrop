#pragma once

class QWindow;

namespace lw::platform {

// Puts a window in front of the others and gives it the keyboard. Only for one
// the user has just asked for: anything else would be in their way.
void bringToFront(QWindow& window);

}  // namespace lw::platform
