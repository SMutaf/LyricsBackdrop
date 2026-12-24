#pragma once

#include "core/lyrics_result.h"

#include <QByteArray>
#include <QtGlobal>

namespace lw::lyrics {

// Identifier recorded in LyricsResult::providerId for anything that came from
// LRCLIB, including entries later served from the cache.
inline constexpr const char* kLrclibProviderId = "lrclib";

// A version of a song LRCLIB knows about: what the duration match chooses
// between.
struct LrclibCandidate {
    qint64 id = 0;
    QString trackName;
    QString artistName;
    QString albumName;
    qint64 durationMs = 0;
    bool instrumental = false;
    QString plainLyrics;
    QString syncedLyrics;

    // The same song as a Lyricsfile, and whether that says when each word is
    // sung.
    QString lyricsfile;
    bool hasWordSync = false;

    [[nodiscard]] bool hasLyrics() const {
        return !syncedLyrics.isEmpty() || !plainLyrics.isEmpty();
    }
};

// A version whose duration is further than this from the track's is still
// usable, but its timing is suspect and the result says so.
inline constexpr qint64 kDurationToleranceMs = 2000;

// Reads one object, as /api/get answers with. An unparsable body gives an
// empty candidate rather than an error, because a provider that cannot read
// an answer has simply found nothing.
[[nodiscard]] LrclibCandidate parseLrclibCandidate(const QByteArray& json);

// Reads an array, as /api/search answers with.
[[nodiscard]] QList<LrclibCandidate> parseLrclibCandidates(const QByteArray& json);

// Picks the version that fits a track of `durationMs`, preferring one within
// the tolerance, synced lyrics over plain, and synced word by word over synced
// by the line. Returns an index into `candidates`, or -1 when none of them is
// usable.
//
// A duration of zero means the player did not say how long the track is, in
// which case the duration cannot be used to judge anything.
[[nodiscard]] int chooseLrclibCandidate(const QList<LrclibCandidate>& candidates,
                                        qint64 durationMs);

// Turns a candidate into a result: with the time of each word where it has
// them, and from its LRC otherwise. The
// `durationMismatch` flag is set when the candidate's duration is outside the
// tolerance, which is what later warns the user that the timing may drift.
[[nodiscard]] core::LyricsResult toLyricsResult(const LrclibCandidate& candidate,
                                                qint64 durationMs);

}  // namespace lw::lyrics
