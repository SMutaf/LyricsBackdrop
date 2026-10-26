#pragma once

#include <QMetaType>
#include <QString>
#include <QtGlobal>

namespace lw::core {

// Metadata of the currently playing media, exactly as the platform reported
// it. Media sources pass raw values through: cleaning up titles belongs to the
// lyrics module, deciding whether this is music belongs to the classifier.
struct TrackInfo {
    QString title;
    QString artist;
    QString album;
    qint64 durationMs = 0;
    QString sourceApp;  // e.g. "Spotify", "Chrome"

    // True while the platform has not reported anything identifying yet.
    // Metadata often arrives in pieces, so media sources use this to decide
    // whether a change is worth publishing.
    [[nodiscard]] bool isEmpty() const {
        return title.isEmpty() && artist.isEmpty();
    }

    bool operator==(const TrackInfo& other) const = default;
};

}  // namespace lw::core

Q_DECLARE_METATYPE(lw::core::TrackInfo)
