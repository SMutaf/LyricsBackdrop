#include "style/particle_ring.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::style {
namespace {

// Under this much, whatever the music left behind has gone.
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

QString nameOfRingQuality(RingQuality quality) {
    switch (quality) {
    case RingQuality::Low:
        return QStringLiteral("low");
    case RingQuality::High:
        return QStringLiteral("high");
    case RingQuality::Medium:
        break;
    }

    return QStringLiteral("medium");
}

RingQuality ringQualityFromName(const QString& name) {
    if (name == QStringLiteral("low")) {
        return RingQuality::Low;
    }
    if (name == QStringLiteral("high")) {
        return RingQuality::High;
    }

    return RingQuality::Medium;
}

int particlesIn(RingQuality quality) {
    switch (quality) {
    case RingQuality::Low:
        return 4000;
    case RingQuality::High:
        return 40000;
    case RingQuality::Medium:
        break;
    }

    return 12000;
}

bool RingSettings::isUsable() const {
    return radius > 0.0 && spread >= 0.0 && drift >= 0.0 && swirl >= 0.0 && beat >= 0.0;
}

void ParticleRing::configure(const RingSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    m_settings = settings;
}

RingSettings ParticleRing::settings() const {
    return m_settings;
}

void ParticleRing::reset() {
    m_swell = 0.0;
    m_spread = 0.0;

    m_low = 0.0;
    m_middle = 0.0;
    m_high = 0.0;
    m_drums = DrumHits();

    m_fed = false;
}

void ParticleRing::advance(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    const qreal seconds = elapsedMs / 1000.0;

    // The three parts of the sound, each followed so that the ring swells
    // and settles rather than flicking.
    const qreal heardLow = active ? std::clamp<qreal>(frame.bass, 0.0, 1.0) : 0.0;
    const qreal heardMiddle = active ? std::clamp<qreal>(frame.mid, 0.0, 1.0) : 0.0;
    const qreal heardHigh = active ? std::clamp<qreal>(frame.treble, 0.0, 1.0) : 0.0;

    m_low = followed(m_low, heardLow, kSwellMs, kSettleMs, elapsedMs);
    m_middle = followed(m_middle, heardMiddle, kSwellMs, kSettleMs, elapsedMs);
    m_high = followed(m_high, heardHigh, kSwellMs, kSettleMs, elapsedMs);

    // What pushes the ring out: the beat, which is what a drum is, with the
    // bottom of the sound under it so that a bass line without a drum still
    // moves it.
    const qreal beat = active ? std::clamp<qreal>(frame.beatStrength, 0.0, 1.0) : 0.0;
    m_drums.hear(frame, active, seconds);
    const qreal pushed =
        (m_drums.apart ? std::max({m_drums.kick, beat * 0.5, heardLow * 0.6})
                       : std::max(beat, heardLow * 0.6)) *
        m_settings.beat;

    m_swell = followed(m_swell, pushed, kSwellMs, kSettleMs, elapsedMs);

    // A kick is on the ring in the frame it is heard, not over the swell's
    // rise: that rise is what keeps a bass line smooth, and a drum is not one.
    if (m_drums.kickLanded) {
        m_swell = std::max(m_swell, pushed);
    }

    // The hi-hat flares the top of the sound at once.
    m_high = std::max(m_high, m_drums.hat * 0.8);

    // And what spreads the smoke: the same push, taken more slowly both
    // ways, so a beat opens the ring out and it draws itself back in over
    // the bar rather than over the beat.
    const qreal opened =
        std::max({pushed, m_drums.snare * m_settings.beat, heardHigh * 0.5 * m_settings.beat});
    m_spread = followed(m_spread, opened, kSpreadMs, kGatherMs, elapsedMs);

    // The breath, which never stops: a ring with nothing playing is still
    // alive, only slowly.
    m_breath = std::fmod(m_breath + kBreathsPerSecond * seconds, 1.0);

    // The wandering, which travels on its own and faster while something is
    // playing. It only ever goes forwards, so the smoke never rewinds.
    const qreal carried =
        m_settings.swirl * (kDriftPerSecond + kDriftFromMusic * std::clamp(m_middle, 0.0, 1.0));

    m_drift += carried * seconds;

    m_fed = active &&
            (heardLow > kQuiet || heardMiddle > kQuiet || heardHigh > kQuiet || beat > kQuiet);
}

qreal ParticleRing::swell() const {
    // The breath is underneath everything, so the ring is never a circle
    // standing perfectly still.
    const qreal breathing =
        kBreathShare * (0.5 + 0.5 * std::sin(2.0 * std::numbers::pi * m_breath));

    return breathing + m_swell;
}

qreal ParticleRing::spread() const {
    return m_spread;
}

qreal ParticleRing::drift() const {
    return m_drift;
}

qreal ParticleRing::low() const {
    return m_low;
}

qreal ParticleRing::middle() const {
    return m_middle;
}

qreal ParticleRing::high() const {
    return m_high;
}

bool ParticleRing::isAtRest() const {
    // The breath goes on whatever happens, so being at rest is a question
    // about the music rather than about movement: it is at rest when
    // nothing is feeding it and nothing it was fed is still letting go.
    return !m_fed && m_swell <= 0.0 && m_spread <= 0.0 && m_low <= 0.0 && m_middle <= 0.0 &&
           m_high <= 0.0;
}

}  // namespace lw::style
