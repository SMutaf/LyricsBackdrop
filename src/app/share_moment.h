#pragma once

#include "state/lyrics_state.h"

#include <QString>
#include <QtGlobal>

namespace lw::app {

// One moment of a song, held still so that a picture can be made of it.
//
// Taken from what is on when the picture is asked for, and from then on a
// thing of its own: the song may go on, and the next one come, while the line
// to be shown is still being chosen.
//
// What it hands out is a state like the one the desktop is drawn from, with
// one line being sung. A song whose words have no times is given some, evenly
// along it, so that a line of it can be chosen as well; and one with no words
// has a note in their place.
class ShareMoment {
public:
    ShareMoment() = default;
    explicit ShareMoment(const state::LyricsState& live);

    [[nodiscard]] bool hasSong() const;

    // Whether there are words to choose a line of.
    [[nodiscard]] bool hasLines() const;

    // The line in the picture, and which it is among all there are.
    [[nodiscard]] QString text() const;
    [[nodiscard]] int line() const;

    // To the next line with something in it, or the one before. False, and
    // nothing changed, where there is none.
    bool step(int by);
    [[nodiscard]] bool canStep(int by) const;

    // The state to draw, and in it where the song is: far enough into the
    // line for all of its words to have come, and before any of them goes.
    [[nodiscard]] const state::LyricsState& state() const;

    // When the line begins, for a view that has to be led up to it.
    [[nodiscard]] qint64 lineStartMs() const;

    // Another picture of the same song's cover, and the colour taken from it.
    void setCover(const QString& path, const QString& accent);

private:
    [[nodiscard]] int nextFrom(int line, int by) const;
    void settle();

    state::LyricsState m_state;
    bool m_hasLines = false;
};

}  // namespace lw::app
