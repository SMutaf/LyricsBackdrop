#pragma once

#include "core/enums.h"
#include "core/lyrics_document.h"

#include <QMetaType>
#include <QString>

#include <utility>

namespace lw::core {

// What a lyrics provider answers with: the document it found plus the
// metadata the rest of the application needs to judge the match.
struct LyricsResult {
    LyricsDocument document;

    // Identifier of the provider that answered, for logging and caching.
    QString providerId;

    // Set when the only available version's duration differs from the track's
    // by more than the accepted tolerance. The lyrics are still usable, but
    // the timing may drift, and the user is told about it.
    bool durationMismatch = false;

    [[nodiscard]] LyricsKind kind() const {
        return document.kind();
    }

    [[nodiscard]] bool found() const {
        return !document.isEmpty();
    }

    [[nodiscard]] static LyricsResult notFound(QString providerId = {}) {
        return LyricsResult{{}, std::move(providerId), false};
    }

    bool operator==(const LyricsResult& other) const = default;
};

}  // namespace lw::core

Q_DECLARE_METATYPE(lw::core::LyricsResult)
