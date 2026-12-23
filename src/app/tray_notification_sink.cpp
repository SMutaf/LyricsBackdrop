#include "app/tray_notification_sink.h"

#include "app/tray_icon.h"

#include <QString>

namespace lw::app {

TrayNotificationSink::TrayNotificationSink(TrayIcon& tray, QObject* parent)
    : IStatusSink(parent), m_tray(tray) {}

notifications::NoticeChannel TrayNotificationSink::channel() const {
    return notifications::NoticeChannel::Alert;
}

void TrayNotificationSink::present(const notifications::Notice& notice) {
    const QString title =
        notice.track.title.isEmpty() ? QStringLiteral("lyrics-wallpaper") : notice.track.title;

    m_tray.showNotice(title, notice.text);
}

void TrayNotificationSink::trackChanged(const core::TrackInfo& track) {
    Q_UNUSED(track)
}

}  // namespace lw::app
