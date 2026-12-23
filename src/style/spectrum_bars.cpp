#include "style/spectrum_bars.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::style {
namespace {

// Under this much of its own loudest, a bar is down. Anything smaller is a
// row of bars that never quite rests and never stops being drawn.
constexpr qreal kDown = 0.004;

// How loud a bar's own loudest has to be before it is believed. Low,
// because the top of a spectrum is quiet and still worth drawing, but not
// nothing: a bar hearing only hiss would otherwise make a meal of it.
constexpr qreal kQuietestWorthScaling = 0.01;

// And how loud it has to be beside the rest of the row. A band at a
// fiftieth of the loudest thing playing has nothing in it, and measuring
// it against itself would turn its noise into a full bar.
constexpr qreal kQuietestBesideTheRest = 0.02;

// How hard a drum has to be sounding, and how much harder than a moment ago,
// to have been struck just now; how soon after one another can be; and how
// long the light of it lingers.
constexpr qreal kStruckAt = 0.35;
constexpr qreal kStruckBy = 0.12;
constexpr qreal kSoonestKickSeconds = 0.18;
constexpr qreal kKickLingersSeconds = 0.22;

[[nodiscard]] qreal towards(qreal held, qreal wanted, int overMs, int elapsedMs) {
    if (overMs <= 0) {
        return wanted;
    }

    const qreal step = 1.0 - std::exp(-static_cast<double>(elapsedMs) / (overMs / 3.0));
    return held + (wanted - held) * step;
}

}  // namespace

bool SpectrumSettings::isUsable() const {
    return count >= SpectrumBars::kFewestBars && count <= SpectrumBars::kMostBars && riseMs >= 0 &&
           fallMs > 0;
}

void SpectrumBars::configure(const SpectrumSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    const bool sameCount = settings.count == m_settings.count;
    m_settings = settings;

    if (!sameCount || m_bars.size() != settings.count) {
        m_bars.clear();
        m_bars.resize(settings.count);

        // A different row is a different row: it has heard nothing yet, so
        // it has nothing to measure itself against and nothing to breathe
        // with.
        m_loudestOfAll = 0.0;
    }
}

SpectrumSettings SpectrumBars::settings() const {
    return m_settings;
}

void SpectrumBars::reset() {
    m_bars.clear();
    m_bars.resize(m_settings.count);

    m_loudestOfAll = 0.0;
    m_kick = 0.0;
}

qreal SpectrumBars::bandOf(const core::RhythmFrame& frame, int bar) const {
    if (frame.bins.isEmpty() || m_bars.isEmpty()) {
        return 0.0;
    }

    // Mirrored, the two halves are the same spectrum facing opposite ways:
    // the bass meets in the middle and the treble runs out to both ends.
    const int bars = static_cast<int>(m_bars.size());

    qreal along = 0.0;
    if (m_settings.mirrored) {
        const qreal fromMiddle = std::abs(bar - (bars - 1) / 2.0) / std::max(1.0, (bars - 1) / 2.0);
        along = fromMiddle;
    } else {
        along = static_cast<qreal>(bar) / std::max(1, bars - 1);
    }

    // The bands are already log-spaced, so spreading the bars evenly across
    // them spreads them by ear rather than by frequency.
    const qreal place = along * (frame.bins.size() - 1);

    const int lower =
        std::clamp(static_cast<int>(place), 0, static_cast<int>(frame.bins.size()) - 1);
    const int upper = std::min(lower + 1, static_cast<int>(frame.bins.size()) - 1);

    // Between two bands rather than at one, so that more bars than bands is
    // a smooth row rather than a staircase.
    const qreal between = place - lower;
    return frame.bins.at(lower) * (1.0 - between) + frame.bins.at(upper) * between;
}

void SpectrumBars::advance(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    if (m_bars.size() != m_settings.count) {
        reset();
    }

    // What the loudest is forgotten at: a share of itself per frame.
    const qreal forgets = std::exp(-static_cast<double>(elapsedMs) / kForgetsMs);

    // The loudest band in the row, which is what says whether a quiet band
    // is quiet or the whole song is.
    qreal loudestNow = 0.0;
    if (active) {
        for (int index = 0; index < m_bars.size(); ++index) {
            loudestNow = std::max(loudestNow, std::clamp<qreal>(bandOf(frame, index), 0.0, 1.0));
        }
    }

    // The breathing is for while the music is on. With nothing playing the
    // row goes still at once, rather than wandering on for the half minute
    // the forgetting would otherwise take.
    m_loudestOfAll = active ? std::max(loudestNow, m_loudestOfAll * forgets) : 0.0;
    if (m_loudestOfAll < kDown) {
        m_loudestOfAll = 0.0;
    }

    // Where the breathing has got to, for the bars with nothing of their
    // own to do.
    m_idlePhase = std::fmod(m_idlePhase + kIdlePerSecond * elapsedMs / 1000.0, 1.0);

    for (int index = 0; index < m_bars.size(); ++index) {
        Bar& bar = m_bars[index];

        const qreal heard = active ? std::clamp<qreal>(bandOf(frame, index), 0.0, 1.0) : 0.0;

        // Its own loudest, which rises at once and is let go of slowly.
        bar.loudest = std::max(heard, bar.loudest * forgets);

        // Measured against that rather than against full: the top of the
        // spectrum is always quieter than the bottom, and a row drawn
        // straight from the bands is a slope that barely moves at one end.
        //
        // Only where there is something to measure, though: a band with
        // nothing but noise in it would otherwise be scaled up into a full
        // bar of noise, which is the one thing auto gain must not do.
        const bool worthScaling = bar.loudest > kQuietestWorthScaling &&
                                  bar.loudest > m_loudestOfAll * kQuietestBesideTheRest;

        const qreal wanted = worthScaling ? std::clamp<qreal>(heard / bar.loudest, 0.0, 1.0) : 0.0;

        // Fast up and slow down, which is what makes a meter readable.
        const bool rising = wanted > bar.level;
        bar.level =
            towards(bar.level, wanted, rising ? m_settings.riseMs : m_settings.fallMs, elapsedMs);

        if (bar.level < kDown) {
            bar.level = 0.0;
        }
    }

    // Last, once every bar has its own level: a band with nothing in it
    // moves with the ones beside it rather than standing still.
    couple();

    // The kick, felt at once and let go of quickly: a row that stands up
    // together is what reads as a beat from across the room.
    const qreal heardKick = active ? std::clamp<qreal>(frame.kick, 0.0, 1.0) : 0.0;
    m_kick = heardKick > m_kick ? heardKick : towards(m_kick, 0.0, kKickSettlesMs, elapsedMs);
    if (m_kick < kDown) {
        m_kick = 0.0;
    }

    shape();
    movePeaks(elapsedMs);
    hearDrums(frame, active, elapsedMs);
}

void SpectrumBars::hearDrums(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    const qreal seconds = elapsedMs / 1000.0;

    // Round again after an hour, long before a shader's float has nothing
    // left for the fractions.
    m_seconds = std::fmod(m_seconds + seconds, 3600.0);

    // A source that does not tell the drums apart still has a beat.
    const qreal struck =
        active ? std::clamp<qreal>(std::max(frame.kick, frame.beatStrength * 0.92), 0.0, 1.0) : 0.0;

    m_sinceKick = std::min(m_sinceKick + seconds, kLongAgo);
    if (struck > kStruckAt && struck > m_drumBefore + kStruckBy && m_sinceKick > kSoonestKickSeconds) {
        m_sinceKick = 0.0;
    }
    m_drumBefore = struck;

    m_kicked = std::max(struck, m_kicked * std::exp(-seconds / kKickLingersSeconds));
    if (m_kicked < kDown) {
        m_kicked = 0.0;
    }
    m_hat = active ? std::clamp<qreal>(frame.hat, 0.0, 1.0) : 0.0;
}

qreal SpectrumBars::kicked() const {
    return m_kicked;
}

qreal SpectrumBars::sinceKickSeconds() const {
    return m_sinceKick;
}

qreal SpectrumBars::hat() const {
    return m_hat;
}

qreal SpectrumBars::seconds() const {
    return m_seconds;
}

// What a bar's level is raised to before it is drawn.
constexpr qreal kRaised = 0.7;

void SpectrumBars::shape() {
    const int count = static_cast<int>(m_bars.size());
    if (count == 0) {
        return;
    }

    const qreal smooth = std::clamp<qreal>(m_settings.smoothness, 0.0, 1.0);
    const qreal carried = kMostCarried * std::sqrt(smooth);

    // Twice along the row, once each way, which gives every bar the most
    // of any bar's height less the share lost over the distance between
    // them, without comparing every bar with every other.
    //
    // Drawn on a curve that lifts the middle of the range: a bar at a third
    // of its loudest is a bar that is plainly doing something, and drawn
    // straight it is a stub.
    qreal carry = 0.0;
    for (int index = 0; index < count; ++index) {
        const qreal raised = std::pow(m_bars.at(index).level, kRaised);
        carry = std::max(raised, carry * carried);
        m_bars[index].shown = carry;
    }

    carry = 0.0;
    for (int index = count - 1; index >= 0; --index) {
        carry = std::max(m_bars.at(index).shown, carry * carried);
        m_bars[index].shown = carry;
    }

    if (m_kick <= 0.0) {
        return;
    }

    // Lifted by the kick, the bass end most, and by less where a bar is
    // already tall: the kick is a shove, not a wall.
    for (int index = 0; index < count; ++index) {
        qreal along = count > 1 ? static_cast<qreal>(index) / (count - 1) : 0.0;
        if (m_settings.mirrored) {
            along = std::abs(2.0 * along - 1.0);
        }

        const qreal reach = 1.0 - 0.6 * along;
        Bar& bar = m_bars[index];
        bar.shown += kKickLift * m_kick * reach * (1.0 - 0.5 * bar.shown);
        bar.shown = std::clamp<qreal>(bar.shown, 0.0, 1.0);
    }
}

void SpectrumBars::movePeaks(int elapsedMs) {
    const qreal seconds = elapsedMs / 1000.0;

    for (Bar& bar : m_bars) {
        if (!m_settings.peaks) {
            bar.peak = 0.0;
            bar.peakSpeed = 0.0;
            continue;
        }

        if (bar.shown >= bar.peak) {
            // Carried up by the bar, and left there for a moment.
            bar.peak = bar.shown;
            bar.peakRestedMs = 0.0;
            bar.peakSpeed = 0.0;
            continue;
        }

        bar.peakRestedMs += elapsedMs;
        if (bar.peakRestedMs < kPeakRestsMs) {
            continue;
        }

        // Dropped: slowly at first and faster as it goes.
        bar.peakSpeed += kPeakGravity * seconds;
        bar.peak = std::max(bar.peak - bar.peakSpeed * seconds, bar.shown);

        if (bar.peak < kDown) {
            bar.peak = 0.0;
            bar.peakSpeed = 0.0;
        }
    }
}

void SpectrumBars::couple() {
    const qreal amount = std::clamp<qreal>(m_settings.smoothness, 0.0, 1.0);
    if (amount <= 0.0 || m_bars.size() < 3) {
        return;
    }

    // A quarter from each side and a half of its own, turned down by the
    // setting. A band with nothing in it then moves with the ones beside
    // it instead of standing perfectly still.
    QList<qreal> blended;
    blended.reserve(m_bars.size());

    for (int index = 0; index < m_bars.size(); ++index) {
        const qreal left = m_bars.at(std::max(0, index - 1)).level;
        const qreal right =
            m_bars.at(std::min(static_cast<int>(m_bars.size()) - 1, index + 1)).level;

        const qreal mixed = 0.25 * left + 0.5 * m_bars.at(index).level + 0.25 * right;
        blended.append(m_bars.at(index).level * (1.0 - amount) + mixed * amount);
    }

    for (int index = 0; index < m_bars.size(); ++index) {
        m_bars[index].level = blended.at(index);
    }
}

qreal SpectrumBars::heightOf(int bar) const {
    if (bar < 0 || bar >= m_bars.size()) {
        return 0.0;
    }

    const qreal level = m_bars.at(bar).shown;
    if (m_loudestOfAll <= 0.0) {
        // Nothing is playing, so the row is as still as the music.
        return level;
    }

    // While something is playing, no bar stands perfectly still: a slow
    // wave along the row, the size of the row's own loudness and a
    // fraction of a bar tall, so quiet places breathe rather than freeze.
    const qreal along = m_bars.size() > 1 ? static_cast<qreal>(bar) / (m_bars.size() - 1) : 0.0;

    const qreal breath = 0.5 + 0.5 * std::sin(2.0 * std::numbers::pi * (m_idlePhase + along * 1.5));

    return std::clamp<qreal>(std::max(level, kIdleShare * m_loudestOfAll * breath), 0.0, 1.0);
}

qreal SpectrumBars::peakOf(int bar) const {
    if (bar < 0 || bar >= m_bars.size()) {
        return 0.0;
    }

    return std::max(m_bars.at(bar).peak, m_bars.at(bar).shown);
}

bool SpectrumBars::isAtRest() const {
    // While anything in the row has been loud lately the whole row is
    // breathing, so none of it is at rest.
    if (m_loudestOfAll > 0.0) {
        return false;
    }

    for (const Bar& bar : m_bars) {
        if (bar.level > 0.0 || bar.shown > 0.0 || bar.peak > 0.0) {
            return false;
        }
    }

    return true;
}

}  // namespace lw::style
