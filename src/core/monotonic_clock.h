#pragma once

#include "core/i_clock.h"

namespace lw::core {

// The production clock, backed by the platform's steady clock.
//
// All instances share the same origin, so timestamps taken from different
// instances are comparable.
class MonotonicClock final : public IClock {
public:
    [[nodiscard]] qint64 nowMs() const override;
};

}  // namespace lw::core
