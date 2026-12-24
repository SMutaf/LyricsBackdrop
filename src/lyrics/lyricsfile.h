#pragma once

#include "core/lyrics_line.h"

#include <QList>
#include <QString>

namespace lw::lyrics {

// Reads the words' own times out of a Lyricsfile, which is how LRCLIB says
// when each word of a song is sung: a small YAML document with a list of
// lines, each with its start and end, and under it a list of its words.
//
// Only what LRCLIB writes is read, and not YAML as a whole: lists of maps,
// one key to a row, the text plain or in either kind of quotes. Anything
// else in the file is passed over.
//
// The lines come back in the order they are written. One whose words cannot
// be believed -- they do not add up to the line, or were all put at the same
// moment -- comes back without them, as a line that says only when it
// starts. A pause between two lines is put in as an empty line, the way an
// LRC file marks one.
//
// Nothing comes back for a file that times the words of fewer than half its
// lines: that is somebody's unfinished work, and the plain LRC that came with
// it is the better answer.
[[nodiscard]] QList<core::LyricsLine> linesWithWords(const QString& lyricsfile);

}  // namespace lw::lyrics
