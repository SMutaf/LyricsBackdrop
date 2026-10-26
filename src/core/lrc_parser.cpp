#include "core/lrc_parser.h"

#include "core/lyrics_line.h"

#include <QList>
#include <QRegularExpression>
#include <QStringList>
#include <QStringView>

#include <optional>
#include <utility>

namespace lw::core {
namespace {

constexpr qint64 kMsPerSecond = 1000;
constexpr qint64 kMsPerMinute = 60 * kMsPerSecond;
constexpr qsizetype kMaxFractionDigits = 3;

[[nodiscard]] bool isAllDigits(QStringView text) {
    if (text.isEmpty()) {
        return false;
    }
    for (const QChar character : text) {
        if (!character.isDigit()) {
            return false;
        }
    }
    return true;
}

// `mm:ss`, `mm:ss.ff`, `mm:ss.fff` and the `mm:ss:ff` variant. Minutes are not
// capped, because a timestamp past the hour is written as `[62:30.00]`.
[[nodiscard]] std::optional<qint64> parseTimestamp(QStringView content) {
    const qsizetype firstColon = content.indexOf(u':');
    if (firstColon <= 0) {
        return std::nullopt;
    }

    const QStringView minutesText = content.left(firstColon);
    const QStringView rest = content.sliced(firstColon + 1);

    qsizetype separator = -1;
    for (qsizetype index = 0; index < rest.size(); ++index) {
        if (rest.at(index) == u'.' || rest.at(index) == u':') {
            separator = index;
            break;
        }
    }

    const QStringView secondsText = separator < 0 ? rest : rest.left(separator);
    QStringView fractionText = separator < 0 ? QStringView{} : rest.sliced(separator + 1);

    if (!isAllDigits(minutesText) || !isAllDigits(secondsText)) {
        return std::nullopt;
    }

    const qint64 seconds = secondsText.toLongLong();
    if (seconds > 59) {
        return std::nullopt;
    }

    qint64 fractionMs = 0;
    if (separator >= 0) {
        // More precision than milliseconds is simply dropped.
        if (fractionText.size() > kMaxFractionDigits) {
            fractionText = fractionText.left(kMaxFractionDigits);
        }
        if (!isAllDigits(fractionText)) {
            return std::nullopt;
        }

        const qint64 value = fractionText.toLongLong();
        switch (fractionText.size()) {
        case 1:
            fractionMs = value * 100;  // tenths
            break;
        case 2:
            fractionMs = value * 10;  // hundredths, the usual LRC precision
            break;
        default:
            fractionMs = value;
            break;
        }
    }

    return minutesText.toLongLong() * kMsPerMinute + seconds * kMsPerSecond + fractionMs;
}

void applyMetadataTag(QStringView content, LrcMetadata& metadata) {
    const qsizetype colon = content.indexOf(u':');
    if (colon <= 0) {
        return;
    }

    const QString key = content.left(colon).trimmed().toString().toLower();
    const QString value = content.sliced(colon + 1).trimmed().toString();

    if (key == QStringLiteral("ti")) {
        metadata.title = value;
    } else if (key == QStringLiteral("ar")) {
        metadata.artist = value;
    } else if (key == QStringLiteral("al")) {
        metadata.album = value;
    } else if (key == QStringLiteral("by")) {
        metadata.author = value;
    } else if (key == QStringLiteral("offset")) {
        bool ok = false;
        const qint64 offsetMs = value.toLongLong(&ok);
        if (ok) {
            metadata.offsetMs = offsetMs;
            metadata.hasOffset = true;
        }
    } else if (key == QStringLiteral("length")) {
        // Written as a timestamp rather than a number of milliseconds.
        if (const std::optional<qint64> lengthMs = parseTimestamp(content.sliced(colon + 1))) {
            metadata.lengthMs = *lengthMs;
        }
    }
}

}  // namespace

LrcParseResult parseLrc(const QString& text) {
    LrcParseResult result;

    QList<LyricsLine> syncedLines;
    QStringList plainLines;

    const QStringList rawLines = text.split(QRegularExpression{QStringLiteral("\r\n|\r|\n")});
    for (const QString& rawLine : rawLines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) {
            continue;
        }

        QList<qint64> timestamps;
        bool sawTag = false;

        qsizetype cursor = 0;
        while (cursor < line.size() && line.at(cursor) == u'[') {
            const qsizetype closing = line.indexOf(u']', cursor);
            if (closing < 0) {
                // An unterminated bracket: the rest of the line is text.
                break;
            }

            const QStringView content = QStringView{line}.sliced(cursor + 1, closing - cursor - 1);
            if (const std::optional<qint64> timestamp = parseTimestamp(content)) {
                timestamps.append(*timestamp);
            } else {
                applyMetadataTag(content, result.metadata);
                sawTag = true;
            }

            cursor = closing + 1;
        }

        const QString lineText = line.sliced(cursor).trimmed();

        if (!timestamps.isEmpty()) {
            // A line may be stamped several times; the same text belongs at
            // each of those moments.
            for (const qint64 timestamp : timestamps) {
                syncedLines.append(LyricsLine{timestamp, lineText});
            }
        } else if (!sawTag && !lineText.isEmpty()) {
            plainLines.append(lineText);
        }
    }

    if (!syncedLines.isEmpty()) {
        // LyricsDocument sorts the lines, so a file whose timestamps are out
        // of order still produces a usable document.
        result.document = LyricsDocument::synced(std::move(syncedLines));
    } else if (!plainLines.isEmpty()) {
        result.document = LyricsDocument::plain(plainLines.join(QLatin1Char('\n')));
    }

    return result;
}

}  // namespace lw::core
