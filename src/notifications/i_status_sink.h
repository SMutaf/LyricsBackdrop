#pragma once

#include "core/track_info.h"
#include "notifications/notice.h"

#include <QObject>
#include <QString>

namespace lw::notifications {

// Somewhere a status can be shown.
//
// A sink decides how something looks and nothing else. Whether a status
// should be shown at all is the service's decision, so a sink never consults
// a setting, a classification or a history: everything that reaches it has
// already been cleared for showing.
class IStatusSink : public QObject {
    Q_OBJECT

public:
    explicit IStatusSink(QObject* parent = nullptr) : QObject(parent) {}

    [[nodiscard]] virtual NoticeChannel channel() const = 0;

    virtual void present(const Notice& notice) = 0;

    // A new track is playing, so whatever is being shown no longer applies.
    // Sinks that show the track itself use this too.
    virtual void trackChanged(const core::TrackInfo& track) = 0;

signals:
    // The user picked one of the actions a notice offered. The application
    // layer acts on these; the sink only reports them.
    void manualSearchRequested(const lw::core::TrackInfo& track);
    void muteArtistRequested(const QString& artist);
};

}  // namespace lw::notifications
