#pragma once

#include <QtGlobal>

#include <optional>

namespace lw::core {

// What a player has said of the song it is on, put together from what it says
// one thing at a time: what the song is called, how long it is and where in it
// it is.
//
// Where the song changes these come in no fixed order and up to a second or two
// apart. Taken as they come, the new song is looked up with the length of the
// last one, which finds the words of some other recording, or the last one with
// the new one's; and where the new song is gets lost when it was said before
// its name. Spotify now and then never says the new length at all, and goes on
// giving the last song's.
//
// All times are of the monotonic clock, in milliseconds.
class HeardSong {
public:
    // What is said within this long of a song's name is said of that song.
    static constexpr qint64 kTogetherMs = 3000;

    // Off from where the song would have got to by this much, it was moved or
    // is another one.
    static constexpr qint64 kMovedMs = 1500;

    struct Place {
        qint64 positionMs = 0;
        qint64 sampledAtMs = 0;
    };

    // The player is turned to, maybe not for the first time. Where it says it
    // is before its next name is where the song of that name is; what is known
    // of the length stays, since the player may still be giving a wrong one.
    void comeBack();

    void hearTimeline(qint64 positionMs, qint64 sampledAtMs, qint64 durationMs, qint64 nowMs);

    // The song's name was said, and whether it is another one than the last
    // this player gave.
    void hearName(bool another, qint64 nowMs);

    // Whether this player has named a song since it was turned to.
    [[nodiscard]] bool isNamed() const;

    // How long the song is, or nought where only the last song's length has
    // been said.
    [[nodiscard]] qint64 durationMs() const;

    // Where the song was when that was last said, if it was said of this one.
    [[nodiscard]] std::optional<Place> place() const;

private:
    bool m_named = false;
    bool m_everNamed = false;

    // The length last said, since when it is said, and whether a song has
    // been given it already.
    qint64 m_toldMs = 0;
    qint64 m_toldSinceMs = 0;
    bool m_toldIsTaken = false;
    // The length that was the last song's, as long as nothing else is said.
    qint64 m_lastSongsMs = 0;

    std::optional<Place> m_place;
    qint64 m_placeHeardAtMs = 0;
    // When it was last somewhere the song before would not have got to.
    std::optional<qint64> m_movedAtMs;
    // From when on what is said is of this song.
    qint64 m_songSinceMs = 0;
};

}  // namespace lw::core
