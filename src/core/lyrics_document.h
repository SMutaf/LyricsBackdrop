#pragma once

#include "core/enums.h"
#include "core/lyrics_line.h"

#include <QList>
#include <QMetaType>
#include <QString>

namespace lw::core {

// Lyrics for one track: either timestamped lines or a block of plain text.
//
// A document built from synced lines always keeps them sorted by timestamp.
// The sync engine relies on that invariant for its binary search, so the
// ordering is enforced here instead of being trusted from the parser.
class LyricsDocument {
public:
    LyricsDocument() = default;

    [[nodiscard]] static LyricsDocument synced(QList<LyricsLine> lines);
    [[nodiscard]] static LyricsDocument plain(QString text);

    [[nodiscard]] LyricsKind kind() const {
        return m_kind;
    }

    [[nodiscard]] bool isEmpty() const {
        return m_kind == LyricsKind::None;
    }

    // Timestamped lines, sorted by `timeMs`. Empty unless kind() is Synced.
    [[nodiscard]] const QList<LyricsLine>& lines() const {
        return m_lines;
    }

    // Whether any of the lines says when each of its words is sung.
    [[nodiscard]] bool hasWordTimes() const;

    // The same lyrics saying only when each line starts.
    [[nodiscard]] LyricsDocument withoutWordTimes() const;

    // Unsynced text. Empty unless kind() is Plain.
    [[nodiscard]] const QString& plainText() const {
        return m_plainText;
    }

    bool operator==(const LyricsDocument& other) const = default;

private:
    LyricsKind m_kind = LyricsKind::None;
    QList<LyricsLine> m_lines;
    QString m_plainText;
};

}  // namespace lw::core

Q_DECLARE_METATYPE(lw::core::LyricsDocument)
