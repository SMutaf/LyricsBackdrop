#pragma once

#include "core/enums.h"
#include "core/track_info.h"

#include <QMetaType>
#include <QString>

namespace lw::core {

// A status condition reported by a module, together with the track it refers
// to. Routing and presentation are the notification service's job.
struct StatusEvent {
    StatusKind kind = StatusKind::LyricsNotFound;
    TrackInfo track;

    // Optional extra information for logs and tooltips; never required.
    QString detail;

    bool operator==(const StatusEvent& other) const = default;
};

}  // namespace lw::core

Q_DECLARE_METATYPE(lw::core::StatusEvent)
