#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace lw::classifier {

// One recording MusicBrainz offered in answer to a search.
struct MusicBrainzRecording {
    QString title;
    QString artist;

    // How well MusicBrainz thinks it matches the query, from 0 to 100. A
    // search always answers with something, so the score is what separates a
    // real match from the nearest thing in the database.
    int score = 0;
};

// Below this, a result is the database reaching rather than recognising.
inline constexpr int kConfidentScore = 85;

// Reads a recording search answer. An unreadable body gives an empty list:
// nothing was learned, which the caller treats as a failure to look rather
// than as an answer.
[[nodiscard]] QList<MusicBrainzRecording> parseMusicBrainzRecordings(const QByteArray& json);

// Whether the answer contains a match worth believing.
[[nodiscard]] bool hasConfidentMatch(const QList<MusicBrainzRecording>& recordings);

}  // namespace lw::classifier
