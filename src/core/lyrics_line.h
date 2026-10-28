#pragma once

#include <QList>
#include <QMetaType>
#include <QString>
#include <QtGlobal>

namespace lw::core {

// One word of a line, with the moment it is sung.
//
// `startMs` and `endMs` are positions in the track, like a line's own time.
// An end of zero means nobody has said when the word finishes; whoever needs
// one works it out from the word after it.
struct SungWord {
    qint64 startMs = 0;
    qint64 endMs = 0;
    QString text;

    [[nodiscard]] bool hasEnd() const {
        return endMs > startMs;
    }

    bool operator==(const SungWord& other) const = default;
};

// One line of synced lyrics. `timeMs` is the position in the track at which
// the line becomes active, not a wall-clock time.
//
// `words` is filled only when the file said when each word is sung, which is
// what an enhanced LRC file carries and what most files do not. Anything that
// needs word timing for a line without them asks for them to be worked out
// rather than reading this list, so that both kinds of file are drawn the
// same way.
struct LyricsLine {
    qint64 timeMs = 0;
    QString text;
    QList<SungWord> words;

    bool operator==(const LyricsLine& other) const = default;
};

}  // namespace lw::core

Q_DECLARE_METATYPE(lw::core::SungWord)
Q_DECLARE_METATYPE(lw::core::LyricsLine)
