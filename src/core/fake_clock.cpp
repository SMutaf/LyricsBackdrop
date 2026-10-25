#include "core/fake_clock.h"

#include <QtGlobal>

namespace lw::core {

FakeClock::FakeClock(qint64 startMs) : m_nowMs(startMs) {}

qint64 FakeClock::nowMs() const {
    return m_nowMs;
}

void FakeClock::setNowMs(qint64 ms) {
    Q_ASSERT(ms >= m_nowMs);
    m_nowMs = ms;
}

void FakeClock::advanceMs(qint64 deltaMs) {
    Q_ASSERT(deltaMs >= 0);
    m_nowMs += deltaMs;
}

}  // namespace lw::core
