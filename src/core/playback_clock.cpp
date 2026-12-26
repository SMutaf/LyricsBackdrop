#include "core/playback_clock.h"

#include "core/i_clock.h"

#include <QtGlobal>

#include <algorithm>

namespace lw::core {
namespace {

// A player says that a song goes on and where it is in one breath. What was
// said longer than this before it went on is of the song as it stood.
constexpr qint64 kOneBreathMs = 1000;

}  // namespace

PlaybackClock::PlaybackClock(const IClock& clock, QObject* parent)
    : QObject(parent), m_clock(clock) {}

void PlaybackClock::applySample(qint64 samplePositionMs, qint64 sampledAtMs) {
    const qint64 nowMs = m_clock.nowMs();

    // A sample stamped in the future, or absurdly far in the past, says more
    // about the player than about the song. It is taken as current instead.
    qint64 takenAtMs = std::clamp(sampledAtMs, nowMs - kSeekThresholdMs * 60, nowMs);
    const qint64 sanePositionMs = std::max<qint64>(0, samplePositionMs);

    if (!m_hasPosition) {
        anchor(sanePositionMs, takenAtMs);
        m_hasPosition = true;
        emit changed();
        return;
    }

    // The time a song stood still is not time it played for.
    if (m_state == PlaybackState::Playing && takenAtMs < m_resumedAtMs - kOneBreathMs) {
        takenAtMs = m_resumedAtMs;
    }

    // Both numbers are brought to the same moment before being compared, so
    // the age of the sample is not mistaken for drift.
    const qint64 estimatedMs = estimateAtMs(takenAtMs);
    const qint64 errorMs = sanePositionMs - estimatedMs;

    if (qAbs(errorMs) > kSeekThresholdMs) {
        anchor(sanePositionMs, takenAtMs);
        emit seeked(positionMs());
        emit changed();
        return;
    }

    // The player's word is better than the estimate: see the class.
    if (m_state != PlaybackState::Playing || qAbs(errorMs) > kDriftMs) {
        anchor(sanePositionMs, takenAtMs);
        emit changed();
        return;
    }

    // Ordinary drift: only part of the error is taken out now, and the rest by
    // the samples that follow.
    anchor(estimatedMs + errorMs / kDriftCorrectionDivisor, takenAtMs);
    emit changed();
}

void PlaybackClock::setPlaybackState(PlaybackState state) {
    if (m_state == state) {
        return;
    }

    // Re-anchoring at the moment of the change is what freezes the estimate on
    // a pause and resumes it from the same place.
    const qint64 nowMs = m_clock.nowMs();
    anchor(estimateAtMs(nowMs), nowMs);

    m_state = state;
    m_resumedAtMs = state == PlaybackState::Playing && m_hasPosition ? nowMs : -1;
    emit changed();
}

PlaybackState PlaybackClock::playbackState() const {
    return m_state;
}

qint64 PlaybackClock::positionMs() const {
    return estimateAtMs(m_clock.nowMs());
}

bool PlaybackClock::hasPosition() const {
    return m_hasPosition;
}

void PlaybackClock::reset() {
    m_anchorPositionMs = 0;
    m_anchorAtMs = 0;
    m_hasPosition = false;
    m_resumedAtMs = -1;
    emit changed();
}

qint64 PlaybackClock::estimateAtMs(qint64 atMs) const {
    if (!m_hasPosition) {
        return 0;
    }

    if (m_state != PlaybackState::Playing) {
        return m_anchorPositionMs;
    }

    const qint64 elapsedMs = std::max<qint64>(0, atMs - m_anchorAtMs);
    return m_anchorPositionMs + elapsedMs;
}

void PlaybackClock::anchor(qint64 atPositionMs, qint64 atMs) {
    m_anchorPositionMs = std::max<qint64>(0, atPositionMs);
    m_anchorAtMs = atMs;
}

}  // namespace lw::core
