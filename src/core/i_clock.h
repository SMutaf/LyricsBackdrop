#pragma once

#include <QtGlobal>

namespace lw::core {

// Source of monotonic time in milliseconds.
//
// Every time-dependent part of the application takes its time through this
// interface so tests can drive it with a fake clock. Wall-clock time must
// never be used for playback math: it jumps when the system clock is adjusted.
class IClock {
public:
    IClock() = default;
    virtual ~IClock() = default;

    IClock(const IClock&) = delete;
    IClock& operator=(const IClock&) = delete;
    IClock(IClock&&) = delete;
    IClock& operator=(IClock&&) = delete;

    // Milliseconds since an unspecified but fixed origin. Never decreases.
    [[nodiscard]] virtual qint64 nowMs() const = 0;
};

}  // namespace lw::core
