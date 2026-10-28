#include "core/lyrics_document_json.h"

#include "core/enums.h"

#include <QJsonValue>
#include <QString>

#include <utility>

namespace lw::core {
namespace {

const QString kTimeKey = QStringLiteral("t");
const QString kTextKey = QStringLiteral("x");
const QString kKindKey = QStringLiteral("kind");
const QString kLinesKey = QStringLiteral("lines");
const QString kTextFieldKey = QStringLiteral("text");

// Word timing, written only for the lines that have it, so a file or a
// cached row from before any of this reads exactly as it did.
const QString kWordsKey = QStringLiteral("w");
const QString kWordEndKey = QStringLiteral("e");

const QString kSyncedKind = QStringLiteral("synced");
const QString kPlainKind = QStringLiteral("plain");
const QString kNoneKind = QStringLiteral("none");

}  // namespace

QJsonArray linesToJson(const QList<LyricsLine>& lines) {
    QJsonArray array;
    for (const LyricsLine& line : lines) {
        QJsonObject object;

        // A double carries every millisecond value a song can reach exactly,
        // and JSON has no integer type of its own.
        object.insert(kTimeKey, static_cast<double>(line.timeMs));
        object.insert(kTextKey, line.text);

        if (!line.words.isEmpty()) {
            QJsonArray words;
            for (const SungWord& word : line.words) {
                QJsonObject written;
                written.insert(kTimeKey, static_cast<double>(word.startMs));
                written.insert(kTextKey, word.text);

                if (word.hasEnd()) {
                    written.insert(kWordEndKey, static_cast<double>(word.endMs));
                }

                words.append(written);
            }
            object.insert(kWordsKey, words);
        }

        array.append(object);
    }
    return array;
}

QList<LyricsLine> linesFromJson(const QJsonArray& array) {
    QList<LyricsLine> lines;
    lines.reserve(array.size());

    for (const QJsonValue& value : array) {
        if (!value.isObject()) {
            continue;
        }

        const QJsonObject object = value.toObject();

        QList<SungWord> words;
        for (const QJsonValue& entry : object.value(kWordsKey).toArray()) {
            if (!entry.isObject()) {
                continue;
            }

            const QJsonObject written = entry.toObject();
            words.append(SungWord{static_cast<qint64>(written.value(kTimeKey).toDouble()),
                                  static_cast<qint64>(written.value(kWordEndKey).toDouble()),
                                  written.value(kTextKey).toString()});
        }

        lines.append(LyricsLine{static_cast<qint64>(object.value(kTimeKey).toDouble()),
                                object.value(kTextKey).toString(),
                                std::move(words)});
    }

    return lines;
}

QJsonObject documentToJson(const LyricsDocument& document) {
    QJsonObject object;

    switch (document.kind()) {
    case LyricsKind::Synced:
        object.insert(kKindKey, kSyncedKind);
        object.insert(kLinesKey, linesToJson(document.lines()));
        break;
    case LyricsKind::Plain:
        object.insert(kKindKey, kPlainKind);
        object.insert(kTextFieldKey, document.plainText());
        break;
    case LyricsKind::None:
        object.insert(kKindKey, kNoneKind);
        break;
    }

    return object;
}

LyricsDocument documentFromJson(const QJsonObject& object) {
    const QString kind = object.value(kKindKey).toString();

    if (kind == kSyncedKind) {
        return LyricsDocument::synced(linesFromJson(object.value(kLinesKey).toArray()));
    }
    if (kind == kPlainKind) {
        return LyricsDocument::plain(object.value(kTextFieldKey).toString());
    }

    // Anything unrecognised is no lyrics, which every consumer already
    // handles.
    return {};
}

}  // namespace lw::core
