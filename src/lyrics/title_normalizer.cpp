#include "lyrics/title_normalizer.h"

#include <QRegularExpression>
#include <QStringList>

namespace lw::lyrics {
namespace {

// Bracketed notes that describe the upload rather than the song. Anything not
// on this list stays, because brackets are also part of real song names.
const QStringList& junkBracketWords() {
    static const QStringList words = {
        QStringLiteral("official video"),
        QStringLiteral("official music video"),
        QStringLiteral("official audio"),
        QStringLiteral("official lyric video"),
        QStringLiteral("official lyrics video"),
        QStringLiteral("official visualizer"),
        QStringLiteral("official video clip"),
        QStringLiteral("official"),
        QStringLiteral("music video"),
        QStringLiteral("lyric video"),
        QStringLiteral("lyrics video"),
        QStringLiteral("lyric"),
        QStringLiteral("lyrics"),
        QStringLiteral("with lyrics"),
        QStringLiteral("audio"),
        QStringLiteral("visualizer"),
        QStringLiteral("visualiser"),
        QStringLiteral("video"),
        QStringLiteral("mv"),
        QStringLiteral("m/v"),
        QStringLiteral("hd"),
        QStringLiteral("hq"),
        QStringLiteral("4k"),
        QStringLiteral("full hd"),
        QStringLiteral("clip officiel"),
    };
    return words;
}

// Trailing notes introduced by a dash: "- Remastered 2011", "- 2011 Remaster".
const QRegularExpression& trailingRemasterPattern() {
    static const QRegularExpression pattern(
        QStringLiteral(R"([\s]*[-–—][\s]*(\d{4}\s+)?remaster(ed)?(\s+\d{4})?\s*$)"),
        QRegularExpression::CaseInsensitiveOption);
    return pattern;
}

// "feat. X", "ft X", "featuring X", either bracketed or running to the end.
const QRegularExpression& bracketedFeaturePattern() {
    static const QRegularExpression pattern(
        QStringLiteral(R"([\s]*[\(\[]\s*(feat|ft|featuring|with)\b[^\)\]]*[\)\]])"),
        QRegularExpression::CaseInsensitiveOption);
    return pattern;
}

const QRegularExpression& trailingFeaturePattern() {
    static const QRegularExpression pattern(
        QStringLiteral(R"([\s]*[-–—]?\s*\b(feat|ft|featuring)\b\.?\s+.*$)"),
        QRegularExpression::CaseInsensitiveOption);
    return pattern;
}

[[nodiscard]] QString collapseWhitespace(const QString& text) {
    return text.simplified();
}

// Removes bracketed groups whose contents are nothing but decoration.
[[nodiscard]] QString removeJunkBrackets(const QString& title) {
    QString result;
    result.reserve(title.size());

    qsizetype cursor = 0;
    while (cursor < title.size()) {
        const QChar character = title.at(cursor);
        const bool opens = character == u'(' || character == u'[';
        if (!opens) {
            result.append(character);
            ++cursor;
            continue;
        }

        const QChar closing = character == u'(' ? u')' : u']';
        const qsizetype end = title.indexOf(closing, cursor + 1);
        if (end < 0) {
            // Unbalanced: the rest is text as written.
            result.append(QStringView{title}.sliced(cursor));
            break;
        }

        const QString inner = title.sliced(cursor + 1, end - cursor - 1).simplified().toLower();
        if (!junkBracketWords().contains(inner)) {
            result.append(QStringView{title}.sliced(cursor, end - cursor + 1));
        }

        cursor = end + 1;
    }

    return result;
}

// Splits on the first dash that has whitespace on both sides, which is how
// video titles separate the artist from the song.
// A name with nothing between its letters: no case, no spaces, no
// punctuation.
//
// A channel is named by whoever registered it, and the same artist is
// "First Artist", "FirstArtist", "first.artist" and "First_Artist" depending
// on what was free at the time. Comparing the two spellings letter by letter
// is the only way to tell that the name in the title and the name of the
// channel are the same person.
[[nodiscard]] QString foldName(const QString& name) {
    QString folded;
    folded.reserve(name.size());

    for (const QChar character : name.toCaseFolded()) {
        if (character.isLetterOrNumber()) {
            folded.append(character);
        }
    }

    return folded;
}

[[nodiscard]] bool splitOnDash(const QString& text, QString& left, QString& right) {
    static const QRegularExpression separator(QStringLiteral(R"(\s+[-–—]\s+)"));

    const QRegularExpressionMatch match = separator.match(text);
    if (!match.hasMatch()) {
        return false;
    }

    left = text.left(match.capturedStart()).trimmed();
    right = text.sliced(match.capturedEnd()).trimmed();
    return !left.isEmpty() && !right.isEmpty();
}

}  // namespace

QString normalizeTitle(const QString& title) {
    QString result = title.trimmed();
    if (result.isEmpty()) {
        return result;
    }

    result = removeJunkBrackets(result);
    result.remove(bracketedFeaturePattern());
    result.remove(trailingFeaturePattern());
    result.remove(trailingRemasterPattern());

    // Decoration often leaves a dangling separator behind.
    static const QRegularExpression trailingSeparator(QStringLiteral(R"([\s\-–—|]+$)"));
    static const QRegularExpression leadingSeparator(QStringLiteral(R"(^[\s\-–—|]+)"));
    result.remove(trailingSeparator);
    result.remove(leadingSeparator);

    result = collapseWhitespace(result);

    // Everything was decoration. The original is a better guess than nothing.
    return result.isEmpty() ? title.trimmed() : result;
}

bool looksLikeChannelName(const QString& artist) {
    const QString trimmed = artist.trimmed();
    if (trimmed.isEmpty()) {
        return false;
    }

    static const QRegularExpression topic(QStringLiteral(R"(\s+[-–—]\s+topic$)"),
                                          QRegularExpression::CaseInsensitiveOption);
    if (trimmed.contains(topic)) {
        return true;
    }

    // "VEVO" only counts as a suffix, and only when something precedes it.
    return trimmed.size() > 4 && trimmed.endsWith(QStringLiteral("VEVO"), Qt::CaseInsensitive);
}

QString normalizeArtist(const QString& artist) {
    QString result = artist.trimmed();
    if (result.isEmpty()) {
        return result;
    }

    static const QRegularExpression topic(QStringLiteral(R"(\s+[-–—]\s+topic$)"),
                                          QRegularExpression::CaseInsensitiveOption);
    result.remove(topic);

    if (result.size() > 4 && result.endsWith(QStringLiteral("VEVO"), Qt::CaseInsensitive)) {
        result.chop(4);
    }

    static const QRegularExpression officialChannel(
        QStringLiteral(R"(\s+[-–—]\s+official(\s+(artist\s+)?channel)?$)"),
        QRegularExpression::CaseInsensitiveOption);
    result.remove(officialChannel);

    result = collapseWhitespace(result);
    return result.isEmpty() ? artist.trimmed() : result;
}

NormalizedTrack normalize(const core::TrackInfo& track) {
    NormalizedTrack normalized;
    normalized.durationMs = track.durationMs;
    normalized.album = collapseWhitespace(track.album);
    normalized.artist = normalizeArtist(track.artist);
    normalized.title = normalizeTitle(track.title);

    QString left;
    QString right;
    if (splitOnDash(normalized.title, left, right)) {
        if (normalized.artist.isEmpty()) {
            // A video title that carries both names and no artist field.
            normalized.artist = normalizeArtist(left);
            normalized.title = right;
        } else if (foldName(left) == foldName(normalized.artist) && !foldName(left).isEmpty()) {
            // The artist's name repeated inside the title, however the
            // channel it came from happens to spell it.
            normalized.title = right;

            // A title is written for people to read and a channel name is a
            // handle, so where they differ only in spacing the title's
            // version is the one a lyrics service will recognise.
            if (left.contains(QLatin1Char(' ')) && !normalized.artist.contains(QLatin1Char(' '))) {
                normalized.artist = left;
            }
        }

        // Anything else is left alone: a dash in a song name is ordinary, and
        // guessing would search for a title that does not exist.
    }

    normalized.title = collapseWhitespace(normalized.title);
    normalized.artist = collapseWhitespace(normalized.artist);
    return normalized;
}

}  // namespace lw::lyrics
