#pragma once

#include "core/enums.h"

#include <QObject>
#include <QtGlobal>

namespace lw::core {

class IClock;

// Tracks where playback currently is, between the sparse samples the media
// sources provide.
//
// Media sources report a position together with the monotonic timestamp at
// which it was valid. From those two numbers the position is extrapolated for
// free, which is what lets the application follow a song without polling
// anything: while playing, the estimate is the last known position plus the
// time that has passed since it was taken, and while paused it stands still.
//
// Fresh samples rarely match the estimate exactly. A disagreement nobody could
// tell is drift and is corrected a fraction at a time, so the estimate never
// twitches. Anything more is taken as the player says it: it knows, and this can
// only guess when exactly a song was stopped, taken up again or begun. Players
// say so up to a second late, and speak again only every few seconds, so an
// error worn away a part at a time stood beside the singing for a quarter of a
// minute. Beyond kSeekThresholdMs it is a seek, and is said to be one.
class PlaybackClock : public QObject {
    Q_OBJECT

public:
    // Beyond this much disagreement, a sample is a seek rather than drift.
    static constexpr qint64 kSeekThresholdMs = 1000;

    // Up to this much disagreement a sample is drift.
    static constexpr qint64 kDriftMs = 100;

    // How much of an ordinary drift is taken out per sample. A quarter settles
    // within a few samples without ever moving the estimate visibly.
    static constexpr qint64 kDriftCorrectionDivisor = 4;

    // The clock supplies monotonic time and must outlive this object.
    explicit PlaybackClock(const IClock& clock, QObject* parent = nullptr);

    // Feeds in a sample. `sampledAtMs` is the monotonic timestamp at which
    // `positionMs` was valid, which is normally slightly in the past.
    void applySample(qint64 samplePositionMs, qint64 sampledAtMs);

    void setPlaybackState(PlaybackState state);
    [[nodiscard]] PlaybackState playbackState() const;

    // The estimated position right now, or zero while nothing is known.
    [[nodiscard]] qint64 positionMs() const;

    // True once a sample has been seen. Until then positionMs() is only a
    // placeholder.
    [[nodiscard]] bool hasPosition() const;

    // Forgets everything, so the next sample is taken at face value instead of
    // being compared against a stale estimate. Used on a track change, and
    // after the machine wakes from sleep, where the monotonic clock and the
    // player have drifted apart by an unbounded amount.
    void reset();

signals:
    // Anything that invalidates a schedule built from this clock: a new
    // sample, a state change or a reset.
    void changed();

    // The last sample was a jump rather than drift.
    void seeked(qint64 positionMs);

private:
    [[nodiscard]] qint64 estimateAtMs(qint64 atMs) const;
    void anchor(qint64 atPositionMs, qint64 atMs);

    const IClock& m_clock;

    // The estimate is an anchor plus the time elapsed since it was set.
    qint64 m_anchorPositionMs = 0;
    qint64 m_anchorAtMs = 0;

    // When the song was taken up again, or -1 where it has played since its
    // first sample.
    qint64 m_resumedAtMs = -1;

    PlaybackState m_state = PlaybackState::Stopped;
    bool m_hasPosition = false;
};

}  // namespace lw::core
