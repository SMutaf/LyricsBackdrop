#include "notifications/wallpaper_status_sink.h"

#include "notifications/status_notices.h"

#include <algorithm>

namespace lw::notifications {

WallpaperStatusSink::WallpaperStatusSink(QObject* parent) : IStatusSink(parent) {
    m_fadeTimer.setSingleShot(true);
    m_fadeTimer.setInterval(kTransientVisibleMs);
    connect(&m_fadeTimer, &QTimer::timeout, this, [this] { setTransientMessage(QString{}); });
}

NoticeChannel WallpaperStatusSink::channel() const {
    return NoticeChannel::Wallpaper;
}

void WallpaperStatusSink::present(const Notice& notice) {
    if (notice.style == NoticeStyle::Persistent) {
        if (notice.tag.isEmpty() || m_tags.contains(notice.tag)) {
            return;
        }

        m_tags.append(notice.tag);
        emit tagsChanged(m_tags);
        return;
    }

    setTransientMessage(notice.text);

    // Restarting the timer means the newest message gets its full time on
    // screen rather than inheriting what was left of the previous one.
    m_fadeTimer.start();
}

void WallpaperStatusSink::trackChanged(const core::TrackInfo& track) {
    Q_UNUSED(track)

    m_fadeTimer.stop();
    setTransientMessage(QString{});

    if (!m_tags.isEmpty()) {
        m_tags.clear();
        emit tagsChanged(m_tags);
    }
}

QString WallpaperStatusSink::transientMessage() const {
    return m_transientMessage;
}

QStringList WallpaperStatusSink::tags() const {
    return m_tags;
}

int WallpaperStatusSink::transientVisibleMs() const {
    return m_fadeTimer.interval();
}

void WallpaperStatusSink::setTransientVisibleMs(int visibleMs) {
    m_fadeTimer.setInterval(std::max(0, visibleMs));
}

void WallpaperStatusSink::setTransientMessage(const QString& message) {
    if (m_transientMessage == message) {
        return;
    }

    m_transientMessage = message;
    emit transientMessageChanged(m_transientMessage);
}

}  // namespace lw::notifications
