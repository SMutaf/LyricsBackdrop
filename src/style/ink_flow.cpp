#include "style/ink_flow.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::style {
namespace {

constexpr qreal kQuiet = 0.004;

[[nodiscard]] qreal towards(qreal held, qreal wanted, int overMs, int elapsedMs) {
    if (overMs <= 0) {
        return wanted;
    }

    const qreal step = 1.0 - std::exp(-static_cast<double>(elapsedMs) / (overMs / 3.0));
    return held + (wanted - held) * step;
}

[[nodiscard]] qreal followed(qreal held, qreal heard, int upMs, int downMs, int elapsedMs) {
    const bool rising = heard > held;
    const qreal moved = towards(held, heard, rising ? upMs : downMs, elapsedMs);

    return (!rising && moved < kQuiet) ? 0.0 : moved;
}

}  // namespace

QString nameOfInkQuality(InkQuality quality) {
    switch (quality) {
    case InkQuality::Low:
        return QStringLiteral("low");
    case InkQuality::High:
        return QStringLiteral("high");
    case InkQuality::Medium:
        break;
    }

    return QStringLiteral("medium");
}

InkQuality inkQualityFromName(const QString& name) {
    if (name == QStringLiteral("low")) {
        return InkQuality::Low;
    }
    if (name == QStringLiteral("high")) {
        return InkQuality::High;
    }

    return InkQuality::Medium;
}

int particlesIn(InkQuality quality) {
    switch (quality) {
    case InkQuality::Low:
        return 8192;
    case InkQuality::High:
        return 65536;
    case InkQuality::Medium:
        break;
    }

    return 24576;
}

QString nameOfInkPaper(InkPaper paper) {
    switch (paper) {
    case InkPaper::Dark:
        return QStringLiteral("dark");
    case InkPaper::Light:
        break;
    }

    return QStringLiteral("light");
}

InkPaper inkPaperFromName(const QString& name) {
    return name == QStringLiteral("dark") ? InkPaper::Dark : InkPaper::Light;
}

bool InkSettings::isUsable() const {
    return trail >= 0.0 && trail <= 1.0 && burst >= 0.0 && turbulence >= 0.0 && coreDrift >= 0.0;
}

void InkFlow::configure(const InkSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    m_settings = settings;
}

InkSettings InkFlow::settings() const {
    return m_settings;
}

void InkFlow::reset() {
    m_burst = 0.0;
    m_low = 0.0;
    m_middle = 0.0;
    m_high = 0.0;

    m_fed = false;
}

void InkFlow::advance(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    const qreal seconds = elapsedMs / 1000.0;

    const qreal heardLow = active ? std::clamp<qreal>(frame.bass, 0.0, 1.0) : 0.0;
    const qreal heardMiddle = active ? std::clamp<qreal>(frame.mid, 0.0, 1.0) : 0.0;
    const qreal heardHigh = active ? std::clamp<qreal>(frame.treble, 0.0, 1.0) : 0.0;

    m_low = followed(m_low, heardLow, kRiseMs, kFallMs, elapsedMs);
    m_middle = followed(m_middle, heardMiddle, kRiseMs, kFallMs, elapsedMs);
    m_high = followed(m_high, heardHigh, kRiseMs, kFallMs, elapsedMs);

    // A throw rather than a swell: it lands on the beat and disperses over
    // the bars after it, which is what makes a tendril shoot out and then
    // take its time curling away.
    const qreal beat = active ? std::clamp<qreal>(frame.beatStrength, 0.0, 1.0) : 0.0;
    const qreal thrown = std::max(beat, heardLow * 0.45);

    m_burst = followed(m_burst, thrown, kThrowMs, kDisperseMs, elapsedMs);

    // How far the flow has carried, which only ever goes forwards.
    m_travelled += flow() * seconds;

    // And where the core has wandered to, which is slow and its own.
    m_coreAngle = std::fmod(
        m_coreAngle + kCoreTurnsPerSecond * (0.4 + 1.2 * m_settings.coreDrift) * seconds, 1.0);

    m_fed = active &&
            (heardLow > kQuiet || heardMiddle > kQuiet || heardHigh > kQuiet || beat > kQuiet);
}

qreal InkFlow::burst() const {
    return m_burst * m_settings.burst;
}

qreal InkFlow::flow() const {
    // There is always some, because ink that stopped moving would be a
    // picture of ink rather than ink. A quiet passage thins out and drifts;
    // it does not freeze.
    return kSlowestFlow + (1.0 - kSlowestFlow) * std::clamp(m_low * 0.8 + m_burst * 0.4, 0.0, 1.0);
}

qreal InkFlow::turbulence() const {
    return m_settings.turbulence * (0.35 + 0.9 * std::clamp(m_middle, 0.0, 1.0));
}

qreal InkFlow::detail() const {
    return std::clamp(m_high, 0.0, 1.0);
}

QPointF InkFlow::core() const {
    // Two circles of nearly the same speed, so the core wanders rather
    // than going round and round.
    const qreal turn = 2.0 * std::numbers::pi * m_coreAngle;

    return {kCoreReach * (std::cos(turn) * 0.7 + std::cos(turn * 1.7) * 0.3),
            kCoreReach * (std::sin(turn * 1.3) * 0.6 + std::sin(turn * 0.6) * 0.4)};
}

qreal InkFlow::travelled() const {
    return m_travelled;
}

bool InkFlow::isAtRest() const {
    return !m_fed && m_burst <= 0.0 && m_low <= 0.0 && m_middle <= 0.0 && m_high <= 0.0;
}

}  // namespace lw::style
