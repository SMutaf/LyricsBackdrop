#include "lyrics/netease_response.h"

#include "core/lrc_parser.h"
#include "lyrics/lrclib_response.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>
#include <QStringList>

#include <limits>

namespace lw::lyrics {
namespace {

// The words NetEase credit lines start with, each followed by a colon:
// lyricist, composer, arranger, producer, mixing, mastering and the label.
// They are specific enough that no song is going to open with one.
const QRegularExpression& creditPattern() {
    static const QRegularExpression pattern(
        QStringLiteral("^\\s*(作词|作曲|编曲|制作人|混音|母带|出品|监制|录音|和声|吉他|贝斯|鼓|"
                       "OP|SP|Producer|Composer|Lyricist|Arranger)\\s*[:：]"),
        QRegularExpression::CaseInsensitiveOption);
    return pattern;
}

// Titles are compared with everything that varies between databases taken
// out: case, spacing and punctuation. "Don't Stop Me Now" and
// "Dont Stop Me Now!" are the same song.
[[nodiscard]] QString foldTitle(const QString& title) {
    QString folded;
    folded.reserve(title.size());

    for (const QChar character : title) {
        if (character.isLetterOrNumber()) {
            folded.append(character.toCaseFolded());
        }
    }

    return folded;
}

[[nodiscard]] qint64 durationDistanceMs(const NeteaseSong& song, qint64 durationMs) {
    // A length either side cannot vouch for is no reason to reject a song;
    // players often report nothing at all.
    if (song.durationMs <= 0 || durationMs <= 0) {
        return 0;
    }

    return qAbs(song.durationMs - durationMs);
}

[[nodiscard]] QString firstArtistName(const QJsonObject& song) {
    // "artists" on the search endpoint, "ar" on the newer one. Only the
    // first is kept: it is what gets searched for elsewhere.
    for (const QString& key : {QStringLiteral("artists"), QStringLiteral("ar")}) {
        const QJsonArray artists = song.value(key).toArray();
        if (!artists.isEmpty()) {
            return artists.first().toObject().value(QStringLiteral("name")).toString();
        }
    }

    return {};
}

[[nodiscard]] qint64 songDurationMs(const QJsonObject& song) {
    // "duration" on the search endpoint, "dt" on the newer one.
    const QJsonValue duration = song.value(QStringLiteral("duration"));
    if (duration.isDouble()) {
        return static_cast<qint64>(duration.toDouble());
    }

    return static_cast<qint64>(song.value(QStringLiteral("dt")).toDouble());
}

}  // namespace

QList<NeteaseSong> parseNeteaseSongs(const QByteArray& json) {
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (!document.isObject()) {
        return {};
    }

    const QJsonArray songs = document.object()
                                 .value(QStringLiteral("result"))
                                 .toObject()
                                 .value(QStringLiteral("songs"))
                                 .toArray();

    QList<NeteaseSong> parsed;
    parsed.reserve(static_cast<qsizetype>(songs.size()));

    for (const QJsonValue& value : songs) {
        const QJsonObject object = value.toObject();

        NeteaseSong song;
        song.id = static_cast<qint64>(object.value(QStringLiteral("id")).toDouble());
        song.title = object.value(QStringLiteral("name")).toString();
        song.artist = firstArtistName(object);
        song.album = object.value(QStringLiteral("album"))
                         .toObject()
                         .value(QStringLiteral("name"))
                         .toString();
        song.durationMs = songDurationMs(object);

        if (song.isValid()) {
            parsed.append(song);
        }
    }

    return parsed;
}

QString parseNeteaseLyrics(const QByteArray& json) {
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (!document.isObject()) {
        return {};
    }

    const QJsonObject object = document.object();

    // Both of these mean the same thing in the end: there is nothing to show.
    if (object.value(QStringLiteral("nolyric")).toBool() ||
        object.value(QStringLiteral("uncollected")).toBool()) {
        return {};
    }

    return object.value(QStringLiteral("lrc")).toObject().value(QStringLiteral("lyric")).toString();
}

QString stripCreditLines(const QString& lrc) {
    const QStringList lines = lrc.split(QLatin1Char('\n'));

    QStringList kept;
    kept.reserve(lines.size());

    for (const QString& line : lines) {
        // Only the text after the timestamps is examined, so that a line is
        // judged on what it says rather than on when it says it.
        const qsizetype lastBracket = line.lastIndexOf(QLatin1Char(']'));
        const QString text = lastBracket < 0 ? line : line.mid(lastBracket + 1);

        if (!creditPattern().match(text).hasMatch()) {
            kept.append(line);
        }
    }

    return kept.join(QLatin1Char('\n'));
}

int chooseNeteaseSong(const QList<NeteaseSong>& songs, const QString& title, qint64 durationMs) {
    const QString wanted = foldTitle(title);

    int best = -1;
    qint64 bestDistanceMs = std::numeric_limits<qint64>::max();
    bool bestTitleMatches = false;

    for (int index = 0; index < songs.size(); ++index) {
        const NeteaseSong& song = songs.at(index);

        const bool titleMatches = !wanted.isEmpty() && foldTitle(song.title) == wanted;
        const qint64 distanceMs = durationDistanceMs(song, durationMs);
        const bool lengthMatches = distanceMs <= kDurationToleranceMs;

        // One or the other has to hold. A song that agrees on neither is
        // something else that happens to share a word.
        if (!titleMatches && !lengthMatches) {
            continue;
        }

        if (best < 0) {
            best = index;
            bestDistanceMs = distanceMs;
            bestTitleMatches = titleMatches;
            continue;
        }

        // The name is the stronger signal: two recordings of a song differ in
        // length, but a song with the right length and the wrong name is a
        // different song.
        bool better = false;
        if (titleMatches != bestTitleMatches) {
            better = titleMatches;
        } else {
            better = distanceMs < bestDistanceMs;
        }

        if (better) {
            best = index;
            bestDistanceMs = distanceMs;
            bestTitleMatches = titleMatches;
        }
    }

    return best;
}

core::LyricsResult toNeteaseResult(const NeteaseSong& song, const QString& lrc, qint64 durationMs) {
    core::LyricsResult result;
    result.providerId = QString::fromUtf8(kNeteaseProviderId);

    const QString cleaned = stripCreditLines(lrc);
    if (cleaned.trimmed().isEmpty()) {
        return result;
    }

    result.document = core::parseLrc(cleaned).document;
    if (result.document.isEmpty()) {
        return result;
    }

    result.durationMismatch = durationDistanceMs(song, durationMs) > kDurationToleranceMs;
    return result;
}

}  // namespace lw::lyrics
