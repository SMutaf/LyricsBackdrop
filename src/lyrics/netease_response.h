#pragma once

#include "core/lyrics_result.h"

#include <QByteArray>
#include <QList>
#include <QString>
#include <QtGlobal>

namespace lw::lyrics {

// Identifier recorded in LyricsResult::providerId for anything that came from
// NetEase, including entries later served from the cache.
inline constexpr const char* kNeteaseProviderId = "netease";

// A song NetEase knows about, as its search endpoint describes it.
struct NeteaseSong {
    qint64 id = 0;
    QString title;
    QString artist;
    QString album;
    qint64 durationMs = 0;

    [[nodiscard]] bool isValid() const {
        return id > 0 && !title.isEmpty();
    }
};

// Reads the search answer. An unparsable body gives an empty list rather than
// an error, because a source that cannot read an answer has simply found
// nothing.
[[nodiscard]] QList<NeteaseSong> parseNeteaseSongs(const QByteArray& json);

// Reads the lyrics answer, which carries LRC text under "lrc"."lyric". Empty
// when the song has none, which NetEase says in several different ways.
[[nodiscard]] QString parseNeteaseLyrics(const QByteArray& json);

// Removes the credit lines NetEase puts at the top of most of its files.
// They carry timestamps and so would otherwise be parsed as lyrics, which
// makes the first thing shown for a song the name of whoever wrote it.
[[nodiscard]] QString stripCreditLines(const QString& lrc);

// Picks the song that fits a track, or -1 when none of them does.
//
// The search is loose and answers with whatever looks vaguely similar,
// including covers, live versions and unrelated songs that share a word. A
// song is only accepted when its title matches the one being looked for or
// its length does, because showing the wrong words confidently is worse than
// showing none.
[[nodiscard]] int chooseNeteaseSong(const QList<NeteaseSong>& songs,
                                    const QString& title,
                                    qint64 durationMs);

// Turns LRC text and the song it came from into a result. The
// `durationMismatch` flag is set the same way every other source sets it, so
// that answers from different sources can be compared.
[[nodiscard]] core::LyricsResult toNeteaseResult(const NeteaseSong& song,
                                                 const QString& lrc,
                                                 qint64 durationMs);

}  // namespace lw::lyrics
