#include "core/lyric_timing.h"

#include <QRegularExpression>
#include <QStringList>

#include <algorithm>

namespace lw::core {
namespace {

// What a word is worth when the time is shared out: its length, with a floor
// so that "I" and "a" are not given nothing at all.
[[nodiscard]] qreal weightOf(const QString& word) {
    return std::max<qreal>(2.0, word.size());
}

// The words of the line as text, in the order they are sung.
[[nodiscard]] QStringList splitWords(const QString& text) {
    static const QRegularExpression whitespace(QStringLiteral("\\s+"));
    return text.split(whitespace, Qt::SkipEmptyParts);
}

// How long the line has to be sung in.
[[nodiscard]] qint64 roomFor(const LyricsLine& line, qint64 nextLineMs, const TimingRules& rules) {
    const qint64 untilNext = nextLineMs > line.timeMs ? nextLineMs - line.timeMs : 0;

    // By the text: a short line cannot take as long as a long one, whatever
    // the gap after it is.
    const qint64 byText = std::max<qint64>(
        rules.shortestWordMs, static_cast<qint64>(line.text.size()) * rules.longestPerCharacterMs);

    qint64 room = std::min(rules.longestLineMs, byText);
    if (untilNext > 0) {
        room = std::min(room, std::max<qint64>(0, untilNext - rules.trailingGapMs));
    }

    return room;
}

// Fills in the end of every word that has none, from the word after it.
void closeEnds(QList<SungWord>& words, qint64 lastEndMs) {
    for (int index = 0; index < words.size(); ++index) {
        if (words[index].hasEnd()) {
            continue;
        }

        const qint64 next = index + 1 < words.size() ? words.at(index + 1).startMs : lastEndMs;
        words[index].endMs = std::max(words.at(index).startMs, next);
    }
}

}  // namespace

QList<SungWord> sungWords(const LyricsLine& line, qint64 nextLineMs, const TimingRules& rules) {
    // What the file said, where it said anything. Only the ends may be
    // missing, and those come from the word that follows.
    if (!line.words.isEmpty()) {
        QList<SungWord> words = line.words;

        const qint64 lastEnd =
            nextLineMs > words.last().startMs
                ? std::max(words.last().startMs, nextLineMs - rules.trailingGapMs)
                : words.last().startMs + rules.shortestWordMs;

        closeEnds(words, lastEnd);
        return words;
    }

    const QStringList texts = splitWords(line.text);
    if (texts.isEmpty()) {
        return {};
    }

    qreal total = 0.0;
    for (const QString& text : texts) {
        total += weightOf(text);
    }

    const qint64 room = roomFor(line, nextLineMs, rules);

    // Every word is given at least something, so a line with no room left at
    // all still arrives word by word rather than all at once.
    const qint64 floorMs = rules.shortestWordMs * texts.size();
    const qint64 shared = std::max(room, floorMs);

    QList<SungWord> words;
    words.reserve(texts.size());

    qreal carried = 0.0;
    qint64 at = line.timeMs;

    for (const QString& text : texts) {
        carried += weightOf(text) / total * static_cast<qreal>(shared);

        // Measured from the start of the line each time rather than added up
        // word by word, so the rounding of one word cannot drift the rest.
        const qint64 until = line.timeMs + static_cast<qint64>(carried);

        words.append(SungWord{at, std::max(at + rules.shortestWordMs, until), text});
        at = words.last().endMs;
    }

    return words;
}

int wordAt(const QList<SungWord>& words, qint64 positionMs) {
    for (int index = 0; index < words.size(); ++index) {
        const SungWord& word = words.at(index);
        if (positionMs < word.startMs) {
            return -1;
        }
        if (positionMs < word.endMs) {
            return index;
        }
    }

    return -1;
}

qreal sungFraction(const QList<SungWord>& words, qint64 positionMs) {
    if (words.isEmpty()) {
        return 0.0;
    }

    qreal total = 0.0;
    for (const SungWord& word : words) {
        total += weightOf(word.text);
    }

    if (total <= 0.0) {
        return 0.0;
    }

    qreal done = 0.0;
    for (const SungWord& word : words) {
        if (positionMs >= word.endMs) {
            done += weightOf(word.text);
            continue;
        }

        if (positionMs > word.startMs) {
            // Partway through this one: the fill crosses the word at the
            // speed the word is being sung at.
            const qreal through = static_cast<qreal>(positionMs - word.startMs) /
                                  static_cast<qreal>(word.endMs - word.startMs);
            done += weightOf(word.text) * through;
        }

        break;
    }

    return std::clamp<qreal>(done / total, 0.0, 1.0);
}

}  // namespace lw::core
