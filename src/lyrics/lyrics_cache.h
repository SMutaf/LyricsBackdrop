#pragma once

#include "core/lyrics_result.h"
#include "lyrics/title_normalizer.h"

#include <QObject>
#include <QString>
#include <QtGlobal>

#include <optional>

namespace lw::lyrics {

// Remembers what has already been looked up, so the same song is not fetched
// twice and so a song whose lyrics do not exist is not asked about on every
// play.
//
// It is not a collection of lyrics. The words are somebody's work, and are here
// so that a song being listened to is not asked for again and again: a song
// not played for kUnplayedMs is forgotten, words and all, and each play starts
// that time over.
//
// Two kinds of entry live here:
//   - lyrics that were found, kept while the song is played, though an entry
//     holding only plain words is flagged for re-checking once it is older
//     than kPlainRecheckMs;
//   - a record that nothing was found, which expires after kNotFoundTtlMs so
//     lyrics added to the service later are eventually picked up.
//
// Everything in here is disposable. Clearing it costs a few lookups and
// nothing else, and it never holds settings.
//
// The database belongs to one thread. The object is built to be moved onto a
// worker thread so that no query ever runs on the thread drawing the screen;
// CachingLyricsProvider does exactly that. Tests use it directly instead.
class LyricsCache : public QObject {
    Q_OBJECT

public:
    static constexpr qint64 kNotFoundTtlMs = 7LL * 24 * 60 * 60 * 1000;

    // How long a song is remembered after it was last played.
    static constexpr qint64 kUnplayedMs = 7LL * 24 * 60 * 60 * 1000;

    // How often an entry holding only plain words is worth asking about
    // again. Services gain synced versions of songs they already had,
    // and asking is the only way to find out.
    static constexpr qint64 kPlainRecheckMs = 3LL * 24 * 60 * 60 * 1000;

    // And one timed by the line, which may since have been timed by the word.
    static constexpr qint64 kLinesRecheckMs = 14LL * 24 * 60 * 60 * 1000;

    // Two versions of a song whose durations differ by more than this are
    // treated as different recordings.
    static constexpr qint64 kDurationToleranceMs = 2000;

    // 2: what NetEase Cloud Music gave is taken out, the application no
    // longer asking it. Most of it was somebody else's words, put to videos
    // that are not songs.
    // 3: when each song was last played.
    // 4: no version is chosen by hand any more, so none is kept for good.
    // 5: the time of each word is kept where it is known. What was found
    // before that is asked about once more.
    // 6: a timed version is searched for where the exact match has no times,
    // and names are read better. What was kept without times is asked about
    // once more, and what was not found is forgotten.
    static constexpr int kSchemaVersion = 6;

    // What a lookup found.
    struct Entry {
        core::LyricsResult result;
        qint64 storedAtMs = 0;

        // Plain words that have been here longer than kPlainRecheckMs, or
        // lines without their words' times longer than kLinesRecheckMs. The
        // entry is still returned and still usable; the flag only says that
        // the sources are worth asking again in case one of them has since
        // gained a better timed version.
        bool worthRechecking = false;
    };

    explicit LyricsCache(QObject* parent = nullptr);
    ~LyricsCache() override;

    // `path` is a file, or ":memory:" for a database that lives only as long
    // as this object. Must be called on the thread that will run the queries.
    [[nodiscard]] bool open(const QString& path);
    void close();
    [[nodiscard]] bool isOpen() const;

    // An answer, or nothing when this track has not been looked up before or
    // the record that nothing was found has expired. `nowMs` is wall clock
    // time, because the expiry has to survive a restart. A song is looked up
    // because it is being played, so finding it here counts as a play.
    [[nodiscard]] std::optional<Entry> lookup(const NormalizedTrack& track, qint64 nowMs);

    // Takes out every song not played for kUnplayedMs. Each lookup does this
    // first; asked for by itself when the application starts, so that they go
    // whether or not anything is played.
    void forgetUnplayed(qint64 nowMs);

    // Records an answer. A result holding nothing is stored as "looked and
    // found nothing", which is what expires.
    void store(const NormalizedTrack& track, const core::LyricsResult& result, qint64 nowMs);

    void clear();
    [[nodiscard]] int entryCount() const;

private:
    [[nodiscard]] bool createSchema();
    [[nodiscard]] bool bringUpToDate();

    QString m_connectionName;
    bool m_open = false;
};

}  // namespace lw::lyrics
