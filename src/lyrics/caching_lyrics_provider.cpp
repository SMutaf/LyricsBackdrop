#include "lyrics/caching_lyrics_provider.h"

#include "core/status_event.h"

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

                    if (entry.has_value()) {
                        m_inFlight.erase(requestId);
                        emit lookupFinished(requestId, true);
                        emit resultReady(requestId, entry->result);
                        return;
                    }

                    emit lookupFinished(requestId, false);
                    m_inner.request(requestId, track);
                },
                Qt::QueuedConnection);
        },
        Qt::QueuedConnection);
}

void CachingLyricsProvider::cancel(quint64 requestId) {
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

    // A result holding nothing is recorded too: that is the record which
    // keeps the same fruitless search from being repeated for a week.
    LyricsCache* cache = m_cache;
    const qint64 storedAtMs = nowMs();
    QMetaObject::invokeMethod(
        cache,
        [cache, normalized, result, storedAtMs] { cache->store(normalized, result, storedAtMs); },
        Qt::QueuedConnection);

    emit resultReady(requestId, result);
}

void CachingLyricsProvider::onInnerFailure(quint64 requestId, const core::StatusEvent& status) {
    if (m_inFlight.erase(requestId) == 0) {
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
