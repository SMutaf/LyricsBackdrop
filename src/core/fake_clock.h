#pragma once

#include "core/i_clock.h"

namespace lw::core {

// A clock whose time only moves when the caller moves it.
//
// It lives in the core module rather than in the test tree so that tests for
// every module can drive time the same way.
class FakeClock final : public IClock {
public:
    explicit FakeClock(qint64 startMs = 0);

    [[nodiscard]] qint64 nowMs() const override;

    // Both setters only move time forward: a monotonic clock never goes
    // backwards, and tests must not be able to pretend otherwise. Going
    // backwards asserts in debug builds.
    void setNowMs(qint64 ms);
    void advanceMs(qint64 deltaMs);

private:
    qint64 m_nowMs;
};

}  // namespace lw::core
