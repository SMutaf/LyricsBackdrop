#include "notifications/notification_service.h"

#include "notifications/i_status_sink.h"
#include "notifications/status_notices.h"

#include <QLoggingCategory>

namespace lw::notifications {
namespace {

Q_LOGGING_CATEGORY(logNotifications, "lw.notifications")

}  // namespace

NotificationService::NotificationService(QObject* parent) : QObject(parent) {}

void NotificationService::addSink(IStatusSink* sink) {
    if (sink == nullptr || m_sinks.contains(sink)) {
        return;
    }

    m_sinks.append(sink);

    connect(sink,
            &IStatusSink::manualSearchRequested,
            this,
            &NotificationService::manualSearchRequested);
    connect(sink, &IStatusSink::muteArtistRequested, this, [this](const QString& artist) {
        muteArtist(artist);
        emit artistMuted(artist);
    });
    connect(sink, &QObject::destroyed, this, [this, sink] { m_sinks.removeAll(sink); });

    // A sink joining mid-track still needs to know what is playing.
    sink->trackChanged(m_currentTrack);
}

void NotificationService::removeSink(IStatusSink* sink) {
    if (sink == nullptr || m_sinks.removeAll(sink) == 0) {
        return;
    }

    disconnect(sink, nullptr, this, nullptr);
}

int NotificationService::sinkCount() const {
    return static_cast<int>(m_sinks.size());
}

void NotificationService::setAlertsEnabled(bool enabled) {
    if (m_alertsEnabled == enabled) {
        return;
    }

    m_alertsEnabled = enabled;

    // Switching them back on does not dig up what was suppressed while they
    // were off: those moments have passed.
    if (!m_alertsEnabled) {
        m_heldAlert.reset();
    }
}

bool NotificationService::alertsEnabled() const {
    return m_alertsEnabled;
}

QString NotificationService::muteKey(const QString& artist) {
    return artist.simplified().toCaseFolded();
}

void NotificationService::setMutedArtists(const QStringList& artists) {
    m_mutedArtists.clear();
    for (const QString& artist : artists) {
        const QString key = muteKey(artist);
        if (!key.isEmpty()) {
            m_mutedArtists.insert(key);
        }
    }

    if (m_heldAlert.has_value() && isArtistMuted(m_heldAlert->track.artist)) {
        m_heldAlert.reset();
    }
}

QStringList NotificationService::mutedArtists() const {
    QStringList artists(m_mutedArtists.constBegin(), m_mutedArtists.constEnd());
    artists.sort();
    return artists;
}

void NotificationService::muteArtist(const QString& artist) {
    const QString key = muteKey(artist);
    if (key.isEmpty()) {
        return;
    }

    m_mutedArtists.insert(key);

    if (m_heldAlert.has_value() && muteKey(m_heldAlert->track.artist) == key) {
        m_heldAlert.reset();
    }
}

void NotificationService::unmuteArtist(const QString& artist) {
    m_mutedArtists.remove(muteKey(artist));
}

bool NotificationService::isArtistMuted(const QString& artist) const {
    return m_mutedArtists.contains(muteKey(artist));
}

void NotificationService::setCurrentTrack(const core::TrackInfo& track) {
    if (m_currentTrack == track) {
        return;
    }

    m_currentTrack = track;
    m_contentClass.reset();
    m_reportedKinds.clear();
    m_alertedKinds.clear();
    m_heldAlert.reset();

    for (IStatusSink* sink : m_sinks) {
        sink->trackChanged(m_currentTrack);
    }
}

const core::TrackInfo& NotificationService::currentTrack() const {
    return m_currentTrack;
}

void NotificationService::setContentClass(classifier::ContentClass contentClass) {
    m_contentClass = contentClass;
    releaseHeldAlert();
}

std::optional<classifier::ContentClass> NotificationService::contentClass() const {
    return m_contentClass;
}

void NotificationService::report(const core::StatusEvent& event) {
    const Notice notice = makeNotice(event);
    const int kind = static_cast<int>(notice.kind);

    // The tooltip and the wallpaper are told once per track per status: a
    // status does not change within a track, so repeating it says nothing.
    if (!m_reportedKinds.contains(kind)) {
        m_reportedKinds.insert(kind);
        deliver(notice, NoticeChannel::Tray);
        deliver(notice, NoticeChannel::Wallpaper);
    }

    if (notice.kind != core::StatusKind::LyricsNotFound) {
        // Nothing else is ever worth interrupting the user over.
        return;
    }

    if (m_alertedKinds.contains(kind)) {
        return;
    }

    if (!m_alertsEnabled || isArtistMuted(notice.track.artist)) {
        return;
    }

    if (!m_contentClass.has_value()) {
        // The lookup finished before the classifier did. Holding the alert
        // rather than dropping it is what keeps the notification from
        // depending on which of the two happens to answer first.
        qCDebug(logNotifications) << "holding an alert until the track is classified";
        m_heldAlert = notice;
        return;
    }

    if (mayAlert(notice)) {
        m_alertedKinds.insert(kind);
        deliver(notice, NoticeChannel::Alert);
    }
}

bool NotificationService::mayAlert(const Notice& notice) const {
    if (!m_alertsEnabled || isArtistMuted(notice.track.artist)) {
        return false;
    }

    // Only music. Uncertain is not a licence to interrupt: being told that a
    // cooking video has no lyrics is worse than being told nothing.
    return m_contentClass == classifier::ContentClass::Music;
}

void NotificationService::releaseHeldAlert() {
    if (!m_heldAlert.has_value()) {
        return;
    }

    const Notice notice = *m_heldAlert;
    m_heldAlert.reset();

    const int kind = static_cast<int>(notice.kind);
    if (m_alertedKinds.contains(kind) || !mayAlert(notice)) {
        return;
    }

    m_alertedKinds.insert(kind);
    deliver(notice, NoticeChannel::Alert);
}

void NotificationService::deliver(const Notice& notice, NoticeChannel channel) {
    for (IStatusSink* sink : m_sinks) {
        if (sink->channel() == channel) {
            sink->present(notice);
        }
    }
}

}  // namespace lw::notifications
