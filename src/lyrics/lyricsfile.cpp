#include "lyrics/lyricsfile.h"

#include <QStringList>
#include <QStringView>

#include <algorithm>
#include <optional>
#include <utility>

namespace lw::lyrics {
namespace {

// Two words closer than this were not sung one after the other: whoever
// timed them pressed the key twice, or did not time them at all.
constexpr qint64 kSameMomentMs = 25;

// A silence at least this long between two lines is a pause of its own.
constexpr qint64 kPauseMs = 4000;

// What a row of the file says: how far in it is, whether it opens an entry
// of a list, and its key and value.
struct Row {
    qsizetype indent = 0;
    bool opens = false;
    QStringView key;
    QStringView value;
};

[[nodiscard]] std::optional<Row> readRow(QStringView line) {
    Row row;
    while (row.indent < line.size() && line.at(row.indent) == u' ') {
        ++row.indent;
    }

    QStringView rest = line.sliced(row.indent);
    if (rest.startsWith(u"- ")) {
        row.opens = true;
        rest = rest.sliced(2);
        // The key of an entry stands as far in as the keys under it.
        row.indent += 2;
        while (rest.startsWith(u' ')) {
            rest = rest.sliced(1);
            ++row.indent;
        }
    }

    const qsizetype colon = rest.indexOf(u':');
    if (colon <= 0) {
        return std::nullopt;
    }
    row.key = rest.first(colon);
    row.value = rest.sliced(colon + 1).trimmed();
    return row;
}

[[nodiscard]] QString readText(QStringView value) {
    if (value.size() >= 2 && value.startsWith(u'\'') && value.endsWith(u'\'')) {
        return value.sliced(1, value.size() - 2).toString().replace(QStringLiteral("''"), QStringLiteral("'"));
    }
    if (value.size() < 2 || !value.startsWith(u'"') || !value.endsWith(u'"')) {
        return value.toString();
    }

    const QStringView quoted = value.sliced(1, value.size() - 2);
    QString text;
    text.reserve(quoted.size());
    for (qsizetype i = 0; i < quoted.size(); ++i) {
        if (quoted.at(i) != u'\\' || i + 1 >= quoted.size()) {
            text += quoted.at(i);
            continue;
        }
        ++i;
        const QChar escaped = quoted.at(i);
        const qsizetype digits = escaped == u'x' ? 2 : escaped == u'u' ? 4 : 0;
        if (digits > 0 && i + digits < quoted.size()) {
            bool ok = false;
            const ushort code = quoted.sliced(i + 1, digits).toUShort(&ok, 16);
            if (ok) {
                text += QChar(code);
                i += digits;
                continue;
            }
        }
        text += escaped == u'n' || escaped == u't' || escaped == u'r' ? QChar(u' ') : escaped;
    }
    return text;
}

struct ReadLine {
    core::LyricsLine line;
    qint64 endMs = 0;
};

[[nodiscard]] QList<ReadLine> readLines(const QString& lyricsfile) {
    QList<ReadLine> lines;

    bool inLines = false;
    qsizetype lineIndent = -1;

    for (const QStringView raw : QStringView{lyricsfile}.split(u'\n')) {
        const std::optional<Row> row = readRow(raw.trimmed().isEmpty() ? QStringView{} : raw);
        if (!row) {
            continue;
        }

        // The file's own keys stand at its edge; only one of them is a list
        // of lines.
        if (row->indent == 0) {
            inLines = row->key == u"lines";
            lineIndent = -1;
            continue;
        }
        if (!inLines) {
            continue;
        }

        if (row->opens && (lineIndent < 0 || row->indent <= lineIndent)) {
            lineIndent = row->indent;
            lines.append(ReadLine{});
        }
        if (lines.isEmpty()) {
            continue;
        }

        ReadLine& current = lines.last();
        if (row->indent == lineIndent) {
            if (row->key == u"text") {
                current.line.text = readText(row->value).simplified();
            } else if (row->key == u"start_ms") {
                current.line.timeMs = row->value.toLongLong();
            } else if (row->key == u"end_ms") {
                current.endMs = row->value.toLongLong();
            }
            continue;
        }

        // Further in than a line's own keys: one of its words.
        if (row->opens) {
            current.line.words.append(core::SungWord{});
        }
        if (current.line.words.isEmpty()) {
            continue;
        }
        core::SungWord& word = current.line.words.last();
        if (row->key == u"text") {
            // The space after a word is kept until the words are put
            // together: a word written in two pieces has none between them.
            word.text = readText(row->value);
        } else if (row->key == u"start_ms") {
            word.startMs = row->value.toLongLong();
        } else if (row->key == u"end_ms") {
            word.endMs = row->value.toLongLong();
        }
    }

    return lines;
}

// The words as they are read in the line. A long word sung over several
// notes may be written in pieces, each with a time of its own: together they
// are one word, which starts where its first piece does.
[[nodiscard]] QList<core::SungWord> wholeWords(const QList<core::SungWord>& pieces) {
    QList<core::SungWord> words;
    bool joins = false;
    for (const core::SungWord& piece : pieces) {
        const QString text = piece.text.trimmed();
        if (text.isEmpty()) {
            joins = false;
            continue;
        }
        if (joins && !piece.text.startsWith(u' ')) {
            words.last().text += text;
            words.last().endMs = piece.endMs;
        } else {
            words.append(core::SungWord{piece.startMs, piece.endMs, text});
        }
        joins = !piece.text.endsWith(u' ');
    }
    return words;
}

[[nodiscard]] bool believable(const core::LyricsLine& line, qint64 endMs) {
    if (line.words.isEmpty()) {
        return false;
    }

    QStringList texts;
    texts.reserve(line.words.size());
    for (const core::SungWord& word : line.words) {
        texts.append(word.text);
    }
    if (texts.join(u' ') != line.text) {
        return false;
    }

    qsizetype together = 0;
    for (qsizetype i = 0; i < line.words.size(); ++i) {
        const qint64 startMs = line.words.at(i).startMs;
        if (startMs < line.timeMs || (endMs > line.timeMs && startMs > endMs)) {
            return false;
        }
        if (i > 0) {
            const qint64 sinceMs = startMs - line.words.at(i - 1).startMs;
            if (sinceMs < 0) {
                return false;
            }
            together += sinceMs < kSameMomentMs ? 1 : 0;
        }
    }
    return together * 3 <= line.words.size() - 1;
}

}  // namespace

QList<core::LyricsLine> linesWithWords(const QString& lyricsfile) {
    QList<ReadLine> read = readLines(lyricsfile);

    qsizetype sung = 0;
    qsizetype timed = 0;
    for (ReadLine& one : read) {
        one.line.words = wholeWords(one.line.words);
        if (one.line.text.isEmpty()) {
            one.line.words.clear();
            continue;
        }
        ++sung;

        if (!believable(one.line, one.endMs)) {
            one.line.words.clear();
            continue;
        }
        ++timed;

        // When the line is over is when its last word is.
        core::SungWord& last = one.line.words.last();
        if (!last.hasEnd() && one.endMs > last.startMs) {
            last.endMs = one.endMs;
        }
    }
    if (timed == 0 || timed * 2 < sung) {
        return {};
    }

    std::stable_sort(read.begin(), read.end(), [](const ReadLine& a, const ReadLine& b) {
        return a.line.timeMs < b.line.timeMs;
    });

    QList<core::LyricsLine> lines;
    lines.reserve(read.size() + 1);
    for (qsizetype i = 0; i < read.size(); ++i) {
        const ReadLine& one = read.at(i);
        const bool last = i + 1 == read.size();
        const bool pause = one.endMs > one.line.timeMs && !one.line.text.isEmpty() &&
                           (last || read.at(i + 1).line.timeMs - one.endMs >= kPauseMs);
        lines.append(one.line);
        if (pause) {
            lines.append(core::LyricsLine{one.endMs, QString{}, {}});
        }
    }
    return lines;
}

}  // namespace lw::lyrics
