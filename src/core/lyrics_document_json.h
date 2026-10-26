#pragma once

#include "core/lyrics_document.h"
#include "core/lyrics_line.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>

namespace lw::core {

// Reading and writing lyrics as JSON.
//
// Two places need it, the cache on disk and the state stream over a socket,
// and a document written by one has to be readable by the other. Keeping the
// encoding here is what stops the two from drifting apart.
//
// JSON rather than LRC text: LRC cannot represent a line whose text begins
// with a bracket without the reader mistaking it for a tag, so a round trip
// through it would quietly corrupt such lines.

[[nodiscard]] QJsonArray linesToJson(const QList<LyricsLine>& lines);
[[nodiscard]] QList<LyricsLine> linesFromJson(const QJsonArray& array);

// Self-describing, so a reader needs nothing but the object itself.
[[nodiscard]] QJsonObject documentToJson(const LyricsDocument& document);
[[nodiscard]] LyricsDocument documentFromJson(const QJsonObject& object);

}  // namespace lw::core
