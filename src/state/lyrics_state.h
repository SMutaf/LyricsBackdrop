#pragma once

#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/track_info.h"

#include <QJsonObject>
#include <QMetaType>
#include <QObject>
#include <QString>
#include <QStringList>

namespace lw::state {
Q_NAMESPACE

// Everything the view needs in order to draw, and nothing else.
//
// This is the whole contract between the application and the view. The view
// knows this struct and the stream that carries it; it knows nothing about
// media sessions, lyrics providers or the sync engine, which is what lets it
// run inside another process entirely.
struct LyricsState {
    core::TrackInfo track;
    core::LyricsDocument document;

    // -1 before the first line of a song, and for plain lyrics, which have no
    // current line at all.
    int activeLineIndex = -1;

    // Where the song had reached when this was sent.
    //
    // It is sent when it jumps rather than as it runs: a view that draws a
    // line filling in as it is sung carries it forward with a clock of its
    // own, so nothing is told the position sixty times a second, least of
    // all down a socket.
    qint64 positionMs = 0;

    // How far ahead of that the words are shown, in milliseconds: a little
    // early, so that they are there when they are sung, and moved by whatever
    // shift the user has set. Each line's turn is worked out with it already;
    // a view that shows the words one by one needs it for each of them.
    qint64 aheadMs = 0;

    core::PlaybackState playbackState = core::PlaybackState::Stopped;

    // A sentence to show briefly, such as "No lyrics found".
    QString statusMessage;

    // Short tags describing the lyrics on screen, such as "not synced".
    QStringList statusTags;

    // The style document, carried as the data it already is. The stream does
    // not look inside: what a look is made of is the view's business, so the
    // document can gain a layer or a property without the protocol changing.
    QJsonObject style;

    // A colour taken from the album art, as text, or empty when there is no
    // art or nothing could be taken from it. Text rather than a colour
    // because the stream carries data and knows nothing about drawing.
    QString accentColor;

    // Where the album art itself is, as a file both sides can open, or
    // empty when there is none. A path rather than the picture: the view
    // may be in another process, and a stream is no place for megabytes of
    // JPEG.
    QString artworkPath;

    // The user can hide the lyrics without stopping the application.
    bool lyricsVisible = true;

    // False while something covers the desktop. It travels with the state
    // because on KDE the view is in the desktop shell's process and the
    // application is the only thing that can know.
    bool desktopVisible = true;

    bool operator==(const LyricsState& other) const = default;
};

// Which part of the state changed. The view animates a line change and
// rebuilds for new lyrics, so it needs to be told which happened rather than
// having to work it out by comparison.
enum class StateField {
    Track,
    Lyrics,
    ActiveLine,
    Position,
    Ahead,
    Playback,
    Status,
    Style,
    Accent,
    Artwork,
    Visibility,
    DesktopVisibility,
};
Q_ENUM_NS(StateField)

}  // namespace lw::state

Q_DECLARE_METATYPE(lw::state::LyricsState)
