#pragma once

#include "core/lyrics_result.h"

namespace lw::lyrics {

// How good an answer is, for choosing between sources that each found
// something.
//
// The order is the whole point. Timing that fits the recording is what makes
// lyrics follow a song, so timed words whose length agrees with the track
// beat timed words written for some other recording of it, and both beat a
// block of text with no timing at all.
enum class LyricsGrade {
    None = 0,            // nothing that can be shown
    Plain = 1,           // words, no timing
    SyncedMismatch = 2,  // timed, but for a recording of a different length
    SyncedMatch = 3,     // timed, and the lengths agree
    WordsMatch = 4,      // the same, with the time of each word
};

// The best there is. An answer this good ends a lookup at once: nothing still
// in flight could beat it, so waiting for it would only cost time.
inline constexpr LyricsGrade kTopGrade = LyricsGrade::WordsMatch;

// Grades an answer.
//
// Whether the durations agree is not worked out here: the source that found
// the version knows how long it is and says so through
// LyricsResult::durationMismatch, which it sets against the same tolerance
// everything else uses.
[[nodiscard]] LyricsGrade gradeOf(const core::LyricsResult& result);

}  // namespace lw::lyrics
