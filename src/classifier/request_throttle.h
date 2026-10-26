#pragma once

#include <QtGlobal>

namespace lw::classifier {

// Keeps requests to a service at or below an agreed rate.
//
// MusicBrainz asks that applications send no more than one request per
// second, and takes it seriously. A caller reserves a slot and is told how
// long to wait before using it; reserving several in a row spaces them out
// rather than refusing them, so a burst of lookups is slowed down instead of
// being dropped.
//
// It holds no timer and asks nothing about the time on its own, which is what
// makes the spacing exactly testable.
class RequestThrottle {
public:
    explicit RequestThrottle(qint64 minimumIntervalMs);

    [[nodiscard]] qint64 minimumIntervalMs() const;

    // Claims the next slot and returns how long to wait before using it, zero
    // when it may be used at once.
    [[nodiscard]] qint64 reserveMs(qint64 nowMs);

    // How long the next reservation would have to wait, without claiming it.
    [[nodiscard]] qint64 peekMs(qint64 nowMs) const;

    // Gives up every reservation, for instance when every pending request has
    // been cancelled.
    void reset();

private:
    qint64 m_minimumIntervalMs;
    qint64 m_nextAllowedAtMs = 0;
    bool m_used = false;
};

}  // namespace lw::classifier
