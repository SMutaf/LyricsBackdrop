#pragma once

#include "classifier/content_class.h"
#include "core/track_info.h"

#include <QString>
#include <QtGlobal>

namespace lw::classifier {

// Every rule for telling music apart from anything else lives in this one
// place, so the guesswork can be improved without touching another module.
//
// Some signals settle the question by themselves: a player that plays nothing
// but music, a channel that exists only to publish music, or a title carrying
// a marker only a music upload uses. Those are decisive, and nothing weighed
// afterwards can overrule them. A full album upload is three quarters of an
// hour long, which says nothing about whether it is music.
//
// What is left is weighed: an album name counts for music, and a length no
// song has counts against it. When the total lands between the two
// thresholds, the answer is Uncertain and the caller may ask a music
// database.

// How much each weighed signal counts for. They are named constants rather
// than numbers buried in the code, because a verdict is only arguable if the
// weights behind it can be read.

// Browsers only fill the album in for something that really is a track on a
// release, which makes it the strongest signal a browser offers.
inline constexpr int kAlbumScore = 3;

// Songs are mostly a few minutes long.
inline constexpr int kPlausibleDurationScore = 1;
inline constexpr int kImplausibleDurationScore = -2;

// Long enough to be a mix, a full album, a stream or a podcast. Added on top
// of the penalty above.
inline constexpr int kVeryLongDurationScore = -2;

// The window a song's length usually falls in.
inline constexpr qint64 kMinSongDurationMs = 90 * 1000;
inline constexpr qint64 kMaxSongDurationMs = 8 * 60 * 1000;

// Beyond this, whatever it is, it is not one song.
inline constexpr qint64 kVeryLongDurationMs = 15 * 60 * 1000;

// Where the lines are drawn. Everything between the two is Uncertain, which
// is the range a music database is worth asking about.
inline constexpr int kMusicScore = 3;
inline constexpr int kNotMusicScore = -2;

// A player that plays nothing but music, such as Spotify or the YouTube Music
// desktop application.
[[nodiscard]] bool isKnownMusicApp(const QString& sourceApp);

// A web browser, where anything at all might be playing.
[[nodiscard]] bool isBrowser(const QString& sourceApp);

// The raw title carries a marker that only music uploads use.
[[nodiscard]] bool hasVideoMarker(const QString& title);

// One of the signals that settles the question on its own.
[[nodiscard]] bool hasDecisiveMusicSignal(const core::TrackInfo& track);

// How strongly the weighed signals point at music, for the cases no decisive
// signal covers. Exposed because a score explains a verdict in a way the
// verdict alone cannot.
[[nodiscard]] int scoreTrack(const core::TrackInfo& track);

// The verdict from the metadata alone, without asking anything outside.
[[nodiscard]] ContentClass classifyByRules(const core::TrackInfo& track);

}  // namespace lw::classifier
