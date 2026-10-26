#pragma once

#include "core/lyrics_document.h"

#include <QString>
#include <QtGlobal>

namespace lw::core {

// The metadata tags an LRC file may carry. Unknown tags are ignored.
struct LrcMetadata {
    QString title;   // [ti:]
    QString artist;  // [ar:]
    QString album;   // [al:]
    QString author;  // [by:]

    // [length:] as milliseconds, zero when absent.
    qint64 lengthMs = 0;

    // [offset:] as milliseconds. It is reported rather than applied to the
    // timestamps: players disagree about whether a positive value shifts the
    // lyrics earlier or later, so guessing here would silently misplace every
    // line of a file that uses it. Applying it is a decision for whoever owns
    // the offset chain.
    qint64 offsetMs = 0;
    bool hasOffset = false;
};

struct LrcParseResult {
    // Synced when at least one timestamp was found, plain when the input had
    // none but held text, and empty otherwise.
    LyricsDocument document;
    LrcMetadata metadata;
};

// Parses LRC text.
//
// Supported timestamps are `[mm:ss]`, `[mm:ss.ff]`, `[mm:ss.fff]` and the
// `[mm:ss:ff]` variant some writers produce. Minutes may exceed 59. A line may
// carry several timestamps, in which case its text is repeated at each of
// them. Lines with a timestamp but no text are kept, because that is how LRC
// marks an instrumental stretch.
//
// Malformed input never throws and never produces garbage lines: a bracket
// that is neither a timestamp nor a known tag is skipped, and if the input
// holds no timestamps at all it comes back as plain lyrics.
[[nodiscard]] LrcParseResult parseLrc(const QString& text);

}  // namespace lw::core
