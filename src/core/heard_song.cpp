#include "core/heard_song.h"

#include <algorithm>

namespace lw::core {

void HeardSong::comeBack() {
    m_named = false;
    m_place.reset();
    m_movedAtMs.reset();
    m_songSinceMs = 0;
}

void HeardSong::hearTimeline(qint64 positionMs,
                             qint64 sampledAtMs,
                             qint64 durationMs,
                             qint64 nowMs) {
    if (durationMs != m_toldMs) {
        m_toldMs = durationMs;
        m_toldSinceMs = nowMs;
        m_toldIsTaken = false;
        // Said to be nothing for a moment, the last song's is still its own.
        if (durationMs > 0) {
            m_lastSongsMs = durationMs == m_lastSongsMs ? m_lastSongsMs : 0;
        }
    }

    // Whether it played or stood still in between is not known for sure, as a
    // player says that late: anywhere from the one to the other is no move.
    if (m_place) {
        const qint64 furthestMs =
            m_place->positionMs + std::max<qint64>(0, sampledAtMs - m_place->sampledAtMs);
        if (positionMs < m_place->positionMs - kMovedMs || positionMs > furthestMs + kMovedMs) {
            m_movedAtMs = nowMs;
        }
    }
    m_place = Place{positionMs, sampledAtMs};
    m_placeHeardAtMs = nowMs;
}

void HeardSong::hearName(bool another, qint64 nowMs) {
    // The first name a player gives is of the song it was already telling the
    // length and the place of.
    if (!m_everNamed) {
        m_toldIsTaken = true;
    } else if (another) {
        const bool isLastSongs = m_toldIsTaken || nowMs - m_toldSinceMs > kTogetherMs;
        m_lastSongsMs = isLastSongs ? m_toldMs : 0;
        m_toldIsTaken = !isLastSongs;
    }
    if (another && m_named) {
        const bool movedWithIt = m_movedAtMs && nowMs - *m_movedAtMs <= kTogetherMs;
        m_songSinceMs = movedWithIt ? *m_movedAtMs : nowMs;
        m_movedAtMs.reset();
    }
    m_named = true;
    m_everNamed = true;
}

bool HeardSong::isNamed() const {
    return m_named;
}

qint64 HeardSong::durationMs() const {
    return m_toldMs == m_lastSongsMs ? 0 : m_toldMs;
}

std::optional<HeardSong::Place> HeardSong::place() const {
    return m_place && m_placeHeardAtMs >= m_songSinceMs ? m_place : std::nullopt;
}

}  // namespace lw::core
