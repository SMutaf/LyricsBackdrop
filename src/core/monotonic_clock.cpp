#include "core/monotonic_clock.h"

#include <chrono>

namespace lw::core {

qint64 MonotonicClock::nowMs() const {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

}  // namespace lw::core
