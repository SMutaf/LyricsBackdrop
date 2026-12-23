#include "lyrics/caching_lyrics_provider.h"

#include "core/status_event.h"
#include "lyrics/lyrics_score.h"

#include <QDateTime>
#include <QLoggingCategory>
#include <QMetaObject>

#include <optional>
#include <utility>

namespace lw::lyrics {
namespace {

Q_LOGGING_CATEGORY(logCache, "lw.lyrics.cache")

}  // namespace

CachingLyricsProvider::CachingLyricsProvider(core::ILyricsProvider& inner,
                                             const QString& databasePath,
                                             QObject* parent)
    : core::ILyricsProvider(parent), m_inner(inner),
      m_clock([] { return QDateTime::currentMSecsSinceEpoch(); }) {
    // The cache object belongs to the worker thread from here on, so it is
    // destroyed there too rather than from this thread.
    m_cache = new LyricsCache;
    m_cache->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_cache, &QObject::deleteLater);
    m_thread.setObjectName(QStringLiteral("lyrics-cache"));
    m_thread.start();

    LyricsCache* cache = m_cache;
    QMetaObject::invokeMethod(
        cache,
        [cache, databasePath] {
            if (!cache->open(databasePath)) {
                qCWarning(logCache) << "running without a cache";
            }
        },
        Qt::QueuedConnection);

    // Songs left unplayed go at the start, and not only when the next one is
    // looked up. From this thread's own queue, so that a clock set right after
    // this object is made is the one asked.
    QMetaObject::invokeMethod(
        this,
        [this, cache] {
            const qint64 startedAtMs = nowMs();
            QMetaObject::invokeMethod(
                cache,
                [cache, startedAtMs] { cache->forgetUnplayed(startedAtMs); },
                Qt::QueuedConnection);
        },
        Qt::QueuedConnection);

    connect(
        &m_inner, &core::ILyricsProvider::resultReady, this, &CachingLyricsProvider::onInnerResult);
    connect(&m_inner,
            &core::ILyricsProvider::requestFailed,
            this,
            &CachingLyricsProvider::onInnerFailure);
}

CachingLyricsProvider::~CachingLyricsProvider() {
    // Nothing on the worker thread may still be running once this object's
    // members start going away.
    m_thread.quit();
    m_thread.wait();
}

QString CachingLyricsProvider::id() const {
    return QStringLiteral("cache");
}

void CachingLyricsProvider::setClock(std::function<qint64()> clock) {
    if (clock) {
        m_clock = std::move(clock);
    }
}

qint64 CachingLyricsProvider::nowMs() const {
    return m_clock();
}

void CachingLyricsProvider::request(quint64 requestId, const core::TrackInfo& track) {
    cancel(requestId);

    const NormalizedTrack normalized = normalize(track);
    if (normalized.title.isEmpty()) {
        emit resultReady(requestId, core::LyricsResult::notFound(id()));
        return;
    }

    m_inFlight.emplace(requestId, normalized);

    LyricsCache* cache = m_cache;
    const qint64 askedAtMs = nowMs();

    QMetaObject::invokeMethod(
        cache,
        [this, cache, requestId, normalized, askedAtMs, track] {
            // On the worker thread: the only place a query runs.
            std::optional<LyricsCache::Entry> entry = cache->lookup(normalized, askedAtMs);

            QMetaObject::invokeMethod(
                this,
                [this, requestId, entry, track] {
                    // Back on the owning thread.
                    if (m_inFlight.find(requestId) == m_inFlight.end()) {
                        return;  // cancelled while the cache was being read
                    }

                    if (entry.has_value() && !entry->worthRechecking) {
                        m_inFlight.erase(requestId);
                        emit lookupFinished(requestId, true);
                        emit resultReady(requestId, entry->result);
                        return;
                    }

                    if (entry.has_value()) {
                        // Plain words, old enough that a timed version may
                        // have appeared since. They are kept to fall back on,
                        // so that asking again can only improve matters.
                        m_fallback.insert_or_assign(requestId, entry->result);
                    }

                    emit lookupFinished(requestId, false);
                    m_inner.request(requestId, track);
                },
                Qt::QueuedConnection);
        },
        Qt::QueuedConnection);
}

void CachingLyricsProvider::cancel(quint64 requestId) {
    m_fallback.erase(requestId);

    if (m_inFlight.erase(requestId) == 0) {
        return;
    }

    m_inner.cancel(requestId);
}

void CachingLyricsProvider::onInnerResult(quint64 requestId, const core::LyricsResult& result) {
    const auto inFlight = m_inFlight.find(requestId);
    if (inFlight == m_inFlight.end()) {
        return;
    }

    const NormalizedTrack normalized = inFlight->second;
    m_inFlight.erase(inFlight);

    core::LyricsResult answer = result;

    const auto fallback = m_fallback.find(requestId);
    if (fallback != m_fallback.end()) {
        // This was a re-check. It counts only if the sources came back with
        // something better than what was already here.
        if (gradeOf(result) <= gradeOf(fallback->second)) {
            answer = fallback->second;
        }
        m_fallback.erase(fallback);
    }

    // Written back either way, so that an answer which changed nothing still
    // moves the next re-check a few days out instead of happening on every
    // play. A result holding nothing is recorded too: that is the record
    // which keeps the same fruitless search from being repeated for a week.
    LyricsCache* cache = m_cache;
    const qint64 storedAtMs = nowMs();
    QMetaObject::invokeMethod(
        cache,
        [cache, normalized, answer, storedAtMs] { cache->store(normalized, answer, storedAtMs); },
        Qt::QueuedConnection);

    emit resultReady(requestId, answer);
}

void CachingLyricsProvider::onInnerFailure(quint64 requestId, const core::StatusEvent& status) {
    if (m_inFlight.erase(requestId) == 0) {
        return;
    }

    const auto fallback = m_fallback.find(requestId);
    if (fallback != m_fallback.end()) {
        // A re-check nobody could make leaves what was already cached
        // exactly as good as it was, so it is served rather than reported as
        // a failure. The entry keeps its old timestamp and will be tried
        // again on the next play.
        const core::LyricsResult kept = fallback->second;
        m_fallback.erase(fallback);
        emit resultReady(requestId, kept);
        return;
    }

    // Nothing is recorded: nobody managed to look, which is not the same as
    // having looked and found nothing, and caching it would hide the lyrics
    // for a week over a momentary outage.
    emit requestFailed(requestId, status);
}

void CachingLyricsProvider::storeOverride(const core::TrackInfo& track,
                                          const core::LyricsResult& result) {
    const NormalizedTrack normalized = normalize(track);
    if (normalized.title.isEmpty()) {
        return;
    }

    LyricsCache* cache = m_cache;
    const qint64 storedAtMs = nowMs();
    QMetaObject::invokeMethod(
        cache,
        [cache, normalized, result, storedAtMs] {
            cache->storeOverride(normalized, result, storedAtMs);
        },
        Qt::QueuedConnection);
}

void CachingLyricsProvider::clearCache() {
    LyricsCache* cache = m_cache;
    QMetaObject::invokeMethod(cache, [cache] { cache->clear(); }, Qt::QueuedConnection);
}

}  // namespace lw::lyrics
