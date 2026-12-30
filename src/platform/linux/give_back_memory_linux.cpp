#include "platform/give_back_memory.h"

#include <cstdlib>

#ifdef __GLIBC__
#include <malloc.h>
#endif

namespace lw::platform {

void giveBackUnusedMemory() {
#ifdef __GLIBC__
    malloc_trim(0);
#endif
}

}  // namespace lw::platform
