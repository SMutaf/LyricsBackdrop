#pragma once

namespace lw::platform {

// Hands back to the system the memory that is set aside but not in use. What
// is still needed comes back by itself the next time it is touched.
void giveBackUnusedMemory();

}  // namespace lw::platform
