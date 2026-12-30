#include "platform/give_back_memory.h"

#include <windows.h>

namespace lw::platform {

// The heap keeps the room of what has been freed wherever something small still
// lies beside it, which after a window full of pictures is most of it. There is
// no asking for that room alone. So every page is let go of, and those in use
// are fetched again at once: they are still in memory, only not counted as ours.
void giveBackUnusedMemory() {
    SetProcessWorkingSetSize(
        GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
}

}  // namespace lw::platform
