#pragma once

#include "core/track_info.h"
#include "notifications/i_status_sink.h"
#include "notifications/notice.h"

#include <QObject>

namespace lw::app {

class TrayIcon;

// Shows a status as a desktop notification.
//
// This is the sink the notification service has been routing to all along.
// Everything about when to show one is already decided by then: only music,
// only a song with no lyrics, once per track, never for a muted artist.
//
// A tray notification carries no buttons, so the two actions the brief asks
// for are reached differently. Clicking the notification opens the manual
// search, which is the one a user wants in the moment; muting an artist is in
// the settings, where it can also be undone.
class TrayNotificationSink final : public notifications::IStatusSink {
    Q_OBJECT

public:
    explicit TrayNotificationSink(TrayIcon& tray, QObject* parent = nullptr);

    [[nodiscard]] notifications::NoticeChannel channel() const override;

    void present(const notifications::Notice& notice) override;
    void trackChanged(const core::TrackInfo& track) override;

private:
    TrayIcon& m_tray;
    core::TrackInfo m_track;
};

}  // namespace lw::app
