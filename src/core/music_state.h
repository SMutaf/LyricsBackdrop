#pragma once

#include <QMetaType>
#include <QtGlobal>

namespace lw::core {

// What the music is doing over seconds, rather than what it is doing this
// instant.
//
// Everything else measured from the sound answers the question "how loud is
// it right now": a level, a beat, a spectrum. None of that can tell a held
// chord from a drum fill, or the quiet before a chorus from the chorus, and
// those are the things that decide what an effect should be doing rather
// than how hard it should be twitching.
//
// All of it is relative to the song it came from. A number that means "loud"
// has to mean loud for this record and not loud for a loudness meter, or a
// quiet record never does anything and a loud one is pinned at full from the
// first bar to the last.
struct MusicState {
    // How loud this moment is for this song, from its own quietest to its
    // own loudest over the last half-minute.
    qreal intensity = 0.0;

    // Held or struck. Nothing at all is a pad, a bowed string, a voice
    // holding a note; one is a drum, a pluck, a hit. It is how fast the
    // spectrum is changing against how much of it there is, so it says
    // nothing about which instrument is playing and is not meant to.
    qreal character = 0.0;

    // How steadily the energy has been climbing over the last few seconds.
    qreal buildUp = 0.0;

    // How hard the drop was, on the frames just after one.
    //
    // It is a moment rather than a level: it is set once when a drop is
    // called and held for a breath so that nothing reading at its own rate
    // can miss it, and it does not come again until the music has calmed
    // down. Anything that wants the moment itself watches for it rising
    // from nothing.
    qreal drop = 0.0;

    // Nothing is playing. Not the same as quiet: a quiet passage still has
    // an intensity, and this does not.
    bool silent = true;
};

}  // namespace lw::core

Q_DECLARE_METATYPE(lw::core::MusicState)
