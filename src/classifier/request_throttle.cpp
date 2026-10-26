#include "classifier/request_throttle.h"

#include <algorithm>

namespace lw::classifier {

RequestThrottle::RequestThrottle(qint64 minimumIntervalMs)
    : m_minimumIntervalMs(std::max<qint64>(0, minimumIntervalMs)) {}

qint64 RequestThrottle::minimumIntervalMs() const {
    return m_minimumIntervalMs;
}

qint64 RequestThrottle::reserveMs(qint64 nowMs) {
    // The first reservation may always go at once. Afterwards the next slot is
    // whichever is later: now, or one interval after the slot handed out last.
    const qint64 slotMs = m_used ? std::max(nowMs, m_nextAllowedAtMs) : nowMs;

    m_used = true;
    m_nextAllowedAtMs = slotMs + m_minimumIntervalMs;

    return std::max<qint64>(0, slotMs - nowMs);
}

qint64 RequestThrottle::peekMs(qint64 nowMs) const {
    if (!m_used) {
        return 0;
    }
    return std::max<qint64>(0, m_nextAllowedAtMs - nowMs);
}

void RequestThrottle::reset() {
    m_used = false;
    m_nextAllowedAtMs = 0;
}

}  // namespace lw::classifier
