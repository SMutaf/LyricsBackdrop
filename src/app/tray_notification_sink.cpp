#include "app/tray_notification_sink.h"

#include "app/tray_icon.h"

#include <QString>

namespace lw::app {

TrayNotificationSink::TrayNotificationSink(TrayIcon& tray, QObject* parent)
    : IStatusSink(parent), m_tray(tray) {
    connect(&m_tray, &TrayIcon::noticeClicked, this, [this] {
        // As close to an action button as a tray notification gets.
        emit manualSearchRequested(m_track);
    });
}

notifications::NoticeChannel TrayNotificationSink::channel() const {
    return notifications::NoticeChannel::Alert;
}

void TrayNotificationSink::present(const notifications::Notice& notice) {
    const QString title =
        notice.track.title.isEmpty() ? QStringLiteral("lyrics-wallpaper") : notice.track.title;

    const QString body =
        notice.offersManualSearch
            ? QStringLiteral("%1. Click to search for them yourself.").arg(notice.text)
            : notice.text;

    m_tray.showNotice(title, body);
}

void TrayNotificationSink::trackChanged(const core::TrackInfo& track) {
    m_track = track;
}

}  // namespace lw::app
