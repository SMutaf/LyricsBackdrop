#pragma once

#include "core/enums.h"

#include <QString>

namespace lw::core {

// A player that is open, whether or not it is the one the song is taken from.
struct MediaPlayer {
    // What the platform knows the application by, the same every time it is
    // opened. A browser is one player, whatever site is playing in it.
    QString id;

    // What people know it by.
    QString name;

    PlaybackState state = PlaybackState::Stopped;

    friend bool operator==(const MediaPlayer&, const MediaPlayer&) = default;
};

}  // namespace lw::core
