#pragma once

#include "core/lyrics_line.h"

#include <QList>
#include <QtGlobal>

namespace lw::core {

// When each word of a line is sung.
//
// Most lyrics carry one timestamp per line and nothing else, but a line drawn
// word by word needs to know when each word arrives. Where the file says, the
// file is believed; where it does not, the words are spread across the time
// the line has, weighted by how long they are, which is close enough that a
// line fills in step with the singing rather than ahead of or behind it.
//
// Everything here is arithmetic on positions in the track. There is no clock
// and no state: the same line and the same neighbour always give the same
// answer.

// How a line is divided when nothing says. These are the only numbers behind
// the guess, so they are stated rather than buried.
struct TimingRules {
    // Left at the end of a line, so the last word is done before the next
    // line arrives rather than exactly as it does.
    qint64 trailingGapMs = 120;

    // No word is given less than this, however short it is: a word nobody
    // can see arrive may as well not be timed.
    qint64 shortestWordMs = 90;

    // As long as a line of words may take, however long the gap to the next
    // line is. What keeps an instrumental break from stretching the last
    // words of the verse before it across half a minute.
    qint64 longestLineMs = 8000;

    // And the same bound again, by the length of the text: a line of three
    // words cannot take as long as a line of twenty. Singing runs at a few
    // characters a second, so this is generous rather than tight.
    qint64 longestPerCharacterMs = 350;
};

// The words of a line, each with the moment it is sung.
//
// `nextLineMs` is when the line after this one begins, or zero when this is
// the last line and nothing says how long it lasts. Words the line already
// carries are used as they are, with any missing end filled in from the word
// after it; otherwise the line's text is split on whitespace and spread over
// the time available.
//
// A line with no text has no words, which is how an instrumental stretch is
// marked in a file and reads as nothing to draw.
[[nodiscard]] QList<SungWord> sungWords(const LyricsLine& line,
                                        qint64 nextLineMs,
                                        const TimingRules& rules = {});

// Which word is being sung at that position in the track, or -1 before the
// first one and after the last. The words must be in order, which is what
// sungWords returns.
[[nodiscard]] int wordAt(const QList<SungWord>& words, qint64 positionMs);

// How much of the line has been sung by that position, from nothing to all
// of it, counted in characters rather than in words so that a long word fills
// as slowly as it is sung. What a line being filled in follows.
[[nodiscard]] qreal sungFraction(const QList<SungWord>& words, qint64 positionMs);

}  // namespace lw::core
