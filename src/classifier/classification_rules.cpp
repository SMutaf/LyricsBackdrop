#include "classifier/classification_rules.h"

#include "lyrics/title_normalizer.h"

#include <QStringList>

namespace lw::classifier {
namespace {

// Matched against the application name a media source reports, which is a
// bundle identifier on Windows and the player's own name on Linux. Substrings
// are used because neither form is predictable.
const QStringList& musicAppFragments() {
    static const QStringList fragments = {
        QStringLiteral("spotify"),      QStringLiteral("youtube music"),
        QStringLiteral("youtubemusic"), QStringLiteral("ytmdesktop"),
        QStringLiteral("tidal"),        QStringLiteral("deezer"),
        QStringLiteral("apple music"),  QStringLiteral("applemusic"),
        QStringLiteral("itunes"),       QStringLiteral("amazon music"),
        QStringLiteral("amazonmusic"),  QStringLiteral("foobar2000"),
        QStringLiteral("musicbee"),     QStringLiteral("audacious"),
        QStringLiteral("rhythmbox"),    QStringLiteral("clementine"),
        QStringLiteral("strawberry"),   QStringLiteral("elisa"),
        QStringLiteral("lollypop"),     QStringLiteral("quodlibet"),
        QStringLiteral("cmus"),         QStringLiteral("mpd"),
        QStringLiteral("navidrome"),    QStringLiteral("plexamp"),
    };
    return fragments;
}

const QStringList& browserFragments() {
    static const QStringList fragments = {
        QStringLiteral("chrome"),
        QStringLiteral("chromium"),
        QStringLiteral("msedge"),
        QStringLiteral("edge"),
        QStringLiteral("firefox"),
        QStringLiteral("brave"),
        QStringLiteral("opera"),
        QStringLiteral("vivaldi"),
        QStringLiteral("safari"),
        QStringLiteral("waterfox"),
        QStringLiteral("librewolf"),
    };
    return fragments;
}

const QStringList& videoMarkers() {
    static const QStringList markers = {
        QStringLiteral("official video"),
        QStringLiteral("official music video"),
        QStringLiteral("official audio"),
        QStringLiteral("official lyric video"),
        QStringLiteral("lyric video"),
        QStringLiteral("lyrics video"),
        QStringLiteral("official visualizer"),
        QStringLiteral("audio oficial"),
        QStringLiteral("video oficial"),
    };
    return markers;
}

[[nodiscard]] bool containsAny(const QString& haystack, const QStringList& needles) {
    const QString folded = haystack.toLower();
    for (const QString& needle : needles) {
        if (folded.contains(needle)) {
            return true;
        }
    }
    return false;
}

}  // namespace

bool isKnownMusicApp(const QString& sourceApp) {
    return !sourceApp.isEmpty() && containsAny(sourceApp, musicAppFragments());
}

bool isBrowser(const QString& sourceApp) {
    return !sourceApp.isEmpty() && containsAny(sourceApp, browserFragments());
}

bool hasVideoMarker(const QString& title) {
    return !title.isEmpty() && containsAny(title, videoMarkers());
}

bool hasDecisiveMusicSignal(const core::TrackInfo& track) {
    // A channel called "First ArtistVEVO" or "First Artist - Topic" exists to
    // publish music and nothing else. The predicate is the one the title
    // normalizer uses, so a channel is recognised identically everywhere.
    if (lyrics::looksLikeChannelName(track.artist)) {
        return true;
    }

    // "(Official Video)" and its relatives are written by whoever uploaded a
    // song, and by nobody else.
    return hasVideoMarker(track.title);
}

int scoreTrack(const core::TrackInfo& track) {
    int score = 0;

    if (!track.album.isEmpty()) {
        score += kAlbumScore;
    }

    if (track.durationMs > 0) {
        if (track.durationMs >= kMinSongDurationMs && track.durationMs <= kMaxSongDurationMs) {
            score += kPlausibleDurationScore;
        } else {
            score += kImplausibleDurationScore;
            if (track.durationMs > kVeryLongDurationMs) {
                score += kVeryLongDurationScore;
            }
        }
    }

    return score;
}

ContentClass classifyByRules(const core::TrackInfo& track) {
    if (track.isEmpty()) {
        // Nothing is playing, so nothing is music.
        return ContentClass::NotMusic;
    }

    if (isKnownMusicApp(track.sourceApp) || hasDecisiveMusicSignal(track)) {
        // Settled; there is nothing left to weigh up. In particular the
        // length is not allowed to argue, because a full album upload is
        // three quarters of an hour long and still music.
        return ContentClass::Music;
    }

    // Browsers and players nobody recognises are judged the same way: by what
    // their metadata looks like. An unknown player is no more trustworthy than
    // a browser tab.
    const int score = scoreTrack(track);
    if (score >= kMusicScore) {
        return ContentClass::Music;
    }
    if (score <= kNotMusicScore) {
        return ContentClass::NotMusic;
    }

    return ContentClass::Uncertain;
}

}  // namespace lw::classifier
