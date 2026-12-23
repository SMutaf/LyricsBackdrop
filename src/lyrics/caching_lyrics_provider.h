#pragma once

#include "core/i_lyrics_provider.h"
#include "core/lyrics_result.h"
#include "core/track_info.h"
#include "lyrics/lyrics_cache.h"
#include "lyrics/title_normalizer.h"

#include <QObject>
#include <QString>
#include <QThread>
#include <QtGlobal>

#include <functional>
#include <map>

namespace lw::lyrics {

// Puts the cache in front of another source.
//
// A lookup asks the cache first. A hit answers immediately and the source
// behind is never contacted; a miss goes through and whatever comes back is
// recorded, including the fact that nothing was found, so the same fruitless
// search is not repeated for a week.
//
// The cache is wrapped around the sources rather than being one of them because
// only a wrapper can do both halves of the job: short-circuiting a lookup and
// recording its answer. It also means a remembered "nothing found" can stop a
// request before it is made, which is the whole point of recording one.
//
// An entry holding only plain words is re-checked once it is a few days
// old, because services gain timed versions of songs they already had, and a
// song not played for a week is forgotten altogether; see LyricsCache. The
// re-check cannot make things worse: what is already cached is kept and
// served if the sources come back with nothing better, or with nothing at
// all.
//
// SQLite work runs on a thread of its own, so a query never holds up the
// thread that draws the screen.
class CachingLyricsProvider final : public core::ILyricsProvider {
    Q_OBJECT

public:
    // `inner` is the source consulted on a miss; it is observed, not owned,
    // and must outlive this object. `databasePath` is a file, or ":memory:".
    CachingLyricsProvider(core::ILyricsProvider& inner,
                          const QString& databasePath,
                          QObject* parent = nullptr);
    ~CachingLyricsProvider() override;

    [[nodiscard]] QString id() const override;

    void request(quint64 requestId, const core::TrackInfo& track) override;
    void cancel(quint64 requestId) override;

    // Records the version the user picked by hand. It is kept until the cache
    // is emptied, and every later lookup of that track answers with it.
    void storeOverride(const core::TrackInfo& track, const core::LyricsResult& result);

    // The cache is disposable; emptying it costs a few lookups and nothing
    // else.
    void clearCache();

    // Wall clock source, replaceable so that expiry can be tested. The
    // expiry has to survive a restart, so it cannot use the monotonic clock
    // the playback side uses.
    void setClock(std::function<qint64()> clock);

signals:
    // Emitted after a lookup, saying whether the cache answered it. Only the
    // debug tools use this; it is how the cache is observed from outside.
    void lookupFinished(quint64 requestId, bool servedFromCache);

private:
    void onInnerResult(quint64 requestId, const core::LyricsResult& result);
    void onInnerFailure(quint64 requestId, const core::StatusEvent& status);
    [[nodiscard]] qint64 nowMs() const;

    core::ILyricsProvider& m_inner;

    // Owned through Qt's deleteLater on thread shutdown, because an object
    // living on another thread must not be destroyed from this one.
    LyricsCache* m_cache = nullptr;
    QThread m_thread;

    std::map<quint64, NormalizedTrack> m_inFlight;

    // What a re-check has to beat, for the lookups that are one. Held
    // only while the sources are being asked again.
    std::map<quint64, core::LyricsResult> m_fallback;
    std::function<qint64()> m_clock;
};

}  // namespace lw::lyrics
