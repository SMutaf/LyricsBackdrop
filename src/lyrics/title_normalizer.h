#pragma once

#include "core/track_info.h"

#include <QString>
#include <QtGlobal>

namespace lw::lyrics {

// What the rest of the lyrics module searches with: the same track, with the
// decoration that media players and video sites add stripped off.
struct NormalizedTrack {
    QString title;
    QString artist;
    QString album;
    qint64 durationMs = 0;

    [[nodiscard]] bool isEmpty() const {
        return title.isEmpty() && artist.isEmpty();
    }

    bool operator==(const NormalizedTrack& other) const = default;
};

// Cleans a track up for searching.
//
// Media sources hand over whatever the player says, which on a video site is
// rarely the name of the song: the title carries "(Official Video)", the
// artist is a channel called "First ArtistVEVO" or "First Artist - Topic", and
// the artist's name is often inside the title rather than in its own field.
// Every lyrics source wants the plain song name, so the cleanup happens once,
// here, and both the cache keys and the queries are built from the result.
//
// The rules are deliberately conservative: anything that could be part of a
// real song name is left alone. Being wrong here means searching for a song
// that does not exist.
[[nodiscard]] NormalizedTrack normalize(const core::TrackInfo& track);

// The individual steps, exposed because they are worth testing on their own
// and because the classifier looks at channel names too.

// Strips decoration such as "(Official Video)", "[Lyric Video]",
// "- Remastered 2011" and "feat. Second Artist".
[[nodiscard]] QString normalizeTitle(const QString& title);

// Turns a channel name into an artist name: "First ArtistVEVO" and
// "First Artist - Topic" both become "First Artist".
[[nodiscard]] QString normalizeArtist(const QString& artist);

// True when the name looks like an upload channel rather than an artist.
[[nodiscard]] bool looksLikeChannelName(const QString& artist);

}  // namespace lw::lyrics
