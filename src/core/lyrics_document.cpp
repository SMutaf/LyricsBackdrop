#include "core/lyrics_document.h"

#include <algorithm>
#include <utility>

namespace lw::core {

LyricsDocument LyricsDocument::synced(QList<LyricsLine> lines) {
    if (lines.isEmpty()) {
        return {};
    }

    // Stable, so lines sharing a timestamp keep their original order.
    std::stable_sort(lines.begin(), lines.end(), [](const LyricsLine& a, const LyricsLine& b) {
        return a.timeMs < b.timeMs;
    });

    LyricsDocument document;
    document.m_kind = LyricsKind::Synced;
    document.m_lines = std::move(lines);
    return document;
}

bool LyricsDocument::hasWordTimes() const {
    return std::any_of(m_lines.cbegin(), m_lines.cend(), [](const LyricsLine& line) {
        return !line.words.isEmpty();
    });
}

LyricsDocument LyricsDocument::withoutWordTimes() const {
    LyricsDocument document = *this;
    for (LyricsLine& line : document.m_lines) {
        line.words.clear();
    }
    return document;
}

LyricsDocument LyricsDocument::plain(QString text) {
    if (text.isEmpty()) {
        return {};
    }

    LyricsDocument document;
    document.m_kind = LyricsKind::Plain;
    document.m_plainText = std::move(text);
    return document;
}

}  // namespace lw::core
