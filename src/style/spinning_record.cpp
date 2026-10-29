#include "style/spinning_record.h"

#include <algorithm>
#include <cmath>

namespace lw::style {
namespace {

// Slower than this is a record standing still: a hundredth of its speed is
// under a degree a second, which nobody can see and nothing should be drawn
// for.
constexpr qreal kStandstill = 0.01;

constexpr qreal kDegreesPerTurn = 360.0;
constexpr qreal kMsPerMinute = 60000.0;

// Towards a speed, the way something with weight reaches one: quickly at
// first and more slowly as it arrives.
[[nodiscard]] qreal towards(qreal held, qreal wanted, int overMs, int elapsedMs) {
    if (overMs <= 0) {
        return wanted;
    }

    const qreal step = 1.0 - std::exp(-static_cast<double>(elapsedMs) / (overMs / 3.0));
    return held + (wanted - held) * step;
}

}  // namespace

bool SpinSettings::isUsable() const {
    return turnsPerMinute > 0.0;
}

void SpinningRecord::configure(const SpinSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    m_settings = settings;
}

SpinSettings SpinningRecord::settings() const {
    return m_settings;
}

void SpinningRecord::stop() {
    m_speed = 0.0;
}

void SpinningRecord::advance(bool playing, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    m_speed = towards(m_speed, playing ? 1.0 : 0.0, playing ? kSpinUpMs : kSpinDownMs, elapsedMs);

    if (!playing && m_speed < kStandstill) {
        // Stopped rather than turning too slowly to see, so that whoever is
        // drawing it has something to stop on.
        m_speed = 0.0;
        return;
    }

    const qreal turns = m_settings.turnsPerMinute * elapsedMs / kMsPerMinute;
    m_angleDegrees += m_speed * turns * kDegreesPerTurn;

    if (m_angleDegrees >= kDegreesPerTurn || m_angleDegrees <= -kDegreesPerTurn) {
        m_angleDegrees = std::fmod(m_angleDegrees, kDegreesPerTurn);
    }
}

qreal SpinningRecord::angleDegrees() const {
    return m_angleDegrees;
}

qreal SpinningRecord::speed() const {
    return std::clamp<qreal>(m_speed, 0.0, 1.0);
}

bool SpinningRecord::isAtRest() const {
    return m_speed <= 0.0;
}

}  // namespace lw::style
