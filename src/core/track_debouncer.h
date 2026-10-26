#pragma once

#include "core/track_info.h"

#include <QObject>
#include <QTimer>

namespace lw::core {

// Collapses a burst of metadata updates into a single settled track.
//
// Platform media sources report metadata as the operating system hands it
// over, which frequently happens in pieces: the title arrives, then the
// artist, then a corrected duration. Everything downstream expects one settled
// track per song, so sources push every update in here and let the debouncer
// decide when the information stopped changing.
//
// All methods must be called on the thread that owns the object; platform
// sources marshal their callbacks before submitting.
class TrackDebouncer : public QObject {
    Q_OBJECT

public:
    static constexpr int kDefaultDelayMs = 300;

    explicit TrackDebouncer(QObject* parent = nullptr);

    [[nodiscard]] int delayMs() const;

    // Changing the delay restarts a pending wait with the new value.
    void setDelayMs(int delayMs);

    // The track most recently published through trackSettled(). Default
    // constructed until something has been published.
    [[nodiscard]] const TrackInfo& settledTrack() const;

    // True while a different track is waiting for the delay to elapse.
    [[nodiscard]] bool hasPendingTrack() const;

    // Records an update. Submitting the track that is already settled cancels
    // a pending wait instead of starting one, so metadata that flickers and
    // comes back never produces a change.
    void submit(const TrackInfo& track);

    // Publishes a pending track right away. Does nothing when nothing is
    // pending.
    void flush();

    // Drops anything pending and forgets what was published, so the next
    // submit() counts as new. Media sources call this when they stop.
    void reset();

signals:
    void trackSettled(const lw::core::TrackInfo& track);

private:
    void publish();

    QTimer m_timer;
    TrackInfo m_settled;
    TrackInfo m_pending;
    bool m_hasPending = false;
};

}  // namespace lw::core
