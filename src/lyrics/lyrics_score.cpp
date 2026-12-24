#include "lyrics/lyrics_score.h"

#include "core/enums.h"

namespace lw::lyrics {

LyricsGrade gradeOf(const core::LyricsResult& result) {
    if (!result.found()) {
        return LyricsGrade::None;
    }

    if (result.kind() != core::LyricsKind::Synced) {
        return LyricsGrade::Plain;
    }

    if (result.durationMismatch) {
        return LyricsGrade::SyncedMismatch;
    }
    return result.document.hasWordTimes() ? LyricsGrade::WordsMatch : LyricsGrade::SyncedMatch;
}

}  // namespace lw::lyrics
