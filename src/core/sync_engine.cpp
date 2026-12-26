#include "core/sync_engine.h"

#include "core/enums.h"
#include "core/i_offset_provider.h"
#include "core/lyrics_line.h"
#include "core/lyrics_result.h"
#include "core/playback_clock.h"

#include <QList>

#include <algorithm>
#include <limits>

namespace lw::core {

SyncEngine::SyncEngine(PlaybackClock& playbackClock, QObject* parent)
    : QObject(parent), m_playbackClock(playbackClock) {
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);

    // The timer only wakes the engine up; the active line is always worked out
    // from the clock again rather than by stepping the index forward. A wake-up
    // that arrives late therefore lands on the right line instead of falling
    // one behind.
    connect(&m_timer, &QTimer::timeout, this, &SyncEngine::reschedule);

    connect(&m_playbackClock, &PlaybackClock::changed, this, [this] { follow(true); });
}

void SyncEngine::setOffsetProvider(IOffsetProvider* provider) {
    if (m_offsetProvider == provider) {
        return;
    }

    if (m_offsetProvider != nullptr) {
        disconnect(m_offsetProvider, &IOffsetProvider::offsetChanged, this, nullptr);
    }

    m_offsetProvider = provider;

    if (m_offsetProvider != nullptr) {
        connect(m_offsetProvider, &IOffsetProvider::offsetChanged, this, &SyncEngine::reschedule);
        connect(m_offsetProvider, &QObject::destroyed, this, [this] {
            m_offsetProvider = nullptr;
            reschedule();
        });
    }

    reschedule();
}

int SyncEngine::leadTimeMs() const {
    return m_leadTimeMs;
}

void SyncEngine::setLeadTimeMs(int leadTimeMs) {
    const int sane = std::max(0, leadTimeMs);
    if (m_leadTimeMs == sane) {
        return;
    }

    m_leadTimeMs = sane;
    reschedule();
}

void SyncEngine::setTrack(const TrackInfo& track) {
    if (m_track == track) {
        return;
    }

    m_track = track;

    // The lyrics of the previous song do not belong to this one, but the
    // lookup for the new one has not failed either, so nothing is reported as
    // unavailable here.
    m_timer.stop();
    m_document = LyricsDocument{};
    setActiveLineIndex(kNoLine);
}

const TrackInfo& SyncEngine::track() const {
    return m_track;
}

void SyncEngine::setLyrics(const LyricsResult& result) {
    m_timer.stop();
    m_document = result.document;
    m_activeLineIndex = kNoLine;

    if (!result.found()) {
        emit lyricsUnavailable();
        return;
    }

    emit lyricsReady(m_document);

    // Plain lyrics are shown as a block and never scroll, so there is nothing
    // to schedule for them.
    if (m_document.kind() == LyricsKind::Synced) {
        reschedule();
    }
}

void SyncEngine::clearLyrics() {
    m_timer.stop();
    m_document = LyricsDocument{};
    setActiveLineIndex(kNoLine);
    emit lyricsUnavailable();
}

const LyricsDocument& SyncEngine::document() const {
    return m_document;
}

int SyncEngine::activeLineIndex() const {
    return m_activeLineIndex;
}

qint64 SyncEngine::aheadMs() const {
    const qint64 offsetMs =
        m_offsetProvider == nullptr ? 0 : m_offsetProvider->offsetMsFor(m_track);

    // The lead time moves the comparison forward so a line becomes active
    // before it is sung; a positive offset means the lyrics belong later and
    // therefore moves it back.
    return m_leadTimeMs - offsetMs;
}

qint64 SyncEngine::msUntilNextLine() const {
    return m_timer.isActive() ? m_timer.remainingTime() : -1;
}

void SyncEngine::reschedule() {
    follow(false);
}

void SyncEngine::follow(bool keepLine) {
    m_timer.stop();

    if (const qint64 ahead = aheadMs(); ahead != m_toldAheadMs) {
        m_toldAheadMs = ahead;
        emit aheadChanged(ahead);
    }

    if (m_document.kind() != LyricsKind::Synced) {
        return;
    }

    const QList<LyricsLine>& lines = m_document.lines();
    if (lines.isEmpty()) {
        return;
    }

    const qint64 positionMs = effectivePositionMs();
    const int index = lineIndexAt(positionMs);

    // A little back is the player putting itself right, not the line before.
    const bool putRight = keepLine && index == m_activeLineIndex - 1 && m_activeLineIndex < lines.size() &&
                          lines.at(m_activeLineIndex).timeMs - positionMs <= kPutRightMs;
    if (!putRight) {
        setActiveLineIndex(index);
    }

    // While paused the position stands still, so the active line cannot change
    // on its own and no wake-up is needed.
    if (m_playbackClock.playbackState() != PlaybackState::Playing) {
        return;
    }

    const int nextIndex = m_activeLineIndex + 1;
    if (nextIndex >= lines.size()) {
        // Past the last line there is nothing left to wait for.
        return;
    }

    const qint64 waitMs = std::max<qint64>(0, lines.at(nextIndex).timeMs - positionMs);
    m_timer.start(static_cast<int>(std::min<qint64>(waitMs, std::numeric_limits<int>::max())));
}

void SyncEngine::setActiveLineIndex(int index) {
    if (m_activeLineIndex == index) {
        return;
    }

    m_activeLineIndex = index;
    emit activeLineChanged(m_activeLineIndex);
}

qint64 SyncEngine::effectivePositionMs() const {
    return m_playbackClock.positionMs() + aheadMs();
}

int SyncEngine::lineIndexAt(qint64 effectivePositionMs) const {
    const QList<LyricsLine>& lines = m_document.lines();

    // The lines are sorted by timestamp, which is an invariant of
    // LyricsDocument, so the active one is found without walking the list.
    const auto after = std::upper_bound(
        lines.cbegin(),
        lines.cend(),
        effectivePositionMs,
        [](qint64 positionMs, const LyricsLine& line) { return positionMs < line.timeMs; });

    return static_cast<int>(after - lines.cbegin()) - 1;
}

}  // namespace lw::core
