#pragma once

#include <QObject>

namespace lw::core {
Q_NAMESPACE

// All enumerations of the core module live in this header because Q_NAMESPACE
// may appear only once per namespace. Registering them with the meta-object
// system gives every value a name for logging and makes the types usable in
// signals, queued connections and QML.

// Playback state of the media session the application follows.
enum class PlaybackState {
    Playing,
    Paused,
    Stopped,
};
Q_ENUM_NS(PlaybackState)

// What a LyricsDocument holds.
enum class LyricsKind {
    None,    // no lyrics at all
    Synced,  // timestamped lines, scrolls with the music
    Plain,   // unsynced text, displayed statically
};
Q_ENUM_NS(LyricsKind)

// Status conditions modules report. Modules never decide how a status is
// shown; the notification service routes it to the configured sinks.
enum class StatusKind {
    LyricsNotFound,
    PlainLyricsOnly,
    DurationMismatch,
    NetworkUnavailable,
};
Q_ENUM_NS(StatusKind)

}  // namespace lw::core
