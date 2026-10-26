#include "notifications/tray_status_sink.h"

#include <QStringList>

namespace lw::notifications {
namespace {

const QString kApplicationName = QStringLiteral("lyrics-wallpaper");

}  // namespace

TrayStatusSink::TrayStatusSink(QObject* parent)
    : IStatusSink(parent), m_tooltip(kApplicationName) {}

NoticeChannel TrayStatusSink::channel() const {
    return NoticeChannel::Tray;
}

void TrayStatusSink::present(const Notice& notice) {
    if (m_statusText == notice.text) {
        return;
    }

    m_statusText = notice.text;
    rebuild();
}

void TrayStatusSink::trackChanged(const core::TrackInfo& track) {
    m_track = track;

    // The previous track's status says nothing about this one.
    m_statusText.clear();
    rebuild();
}

QString TrayStatusSink::tooltip() const {
    return m_tooltip;
}

void TrayStatusSink::rebuild() {
    QStringList lines;

    if (m_track.isEmpty()) {
        lines.append(kApplicationName);
    } else if (m_track.artist.isEmpty()) {
        lines.append(m_track.title);
    } else {
        lines.append(QStringLiteral("%1 — %2").arg(m_track.title, m_track.artist));
    }

    if (!m_statusText.isEmpty()) {
        lines.append(m_statusText);
    }

    const QString tooltip = lines.join(QLatin1Char('\n'));
    if (tooltip == m_tooltip) {
        return;
    }

    m_tooltip = tooltip;
    emit tooltipChanged(m_tooltip);
}

}  // namespace lw::notifications
