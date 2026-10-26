#pragma once

#include "classifier/content_class.h"
#include "core/status_event.h"
#include "core/track_info.h"
#include "notifications/notice.h"

#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

#include <optional>

namespace lw::notifications {

class IStatusSink;

// Routes status events to wherever they should be shown.
//
// Modules report what happened and never decide what becomes of it. All of
// that is here: which channels a status reaches, whether the user has asked
// not to be interrupted, and whether something has already been said about
// this track.
//
// Interrupting the user is held to the strictest rules in the brief: only
// "no lyrics found", only once per track, only when the track is known to be
// music, only when notifications are switched on, and never for an artist the
// user has muted. Everything else goes to the tooltip and the wallpaper,
// where it costs the user nothing.
//
// The classification usually arrives after the lookup does, so an otherwise
// eligible alert is held until the verdict is in rather than being dropped
// for want of one.
class NotificationService : public QObject {
    Q_OBJECT

public:
    explicit NotificationService(QObject* parent = nullptr);

    // Sinks are observed, not owned; they are created by the composition
    // root. Adding one twice, or a null pointer, does nothing.
    void addSink(IStatusSink* sink);
    void removeSink(IStatusSink* sink);
    [[nodiscard]] int sinkCount() const;

    // Settings. "Notifications off" silences the Alert channel only; the
    // tooltip and the wallpaper keep working, because neither interrupts
    // anybody.
    void setAlertsEnabled(bool enabled);
    [[nodiscard]] bool alertsEnabled() const;

    void setMutedArtists(const QStringList& artists);
    [[nodiscard]] QStringList mutedArtists() const;
    void muteArtist(const QString& artist);
    void unmuteArtist(const QString& artist);
    [[nodiscard]] bool isArtistMuted(const QString& artist) const;

    // A new track is playing. Everything said about the previous one is
    // forgotten, including which alerts were already given.
    void setCurrentTrack(const core::TrackInfo& track);
    [[nodiscard]] const core::TrackInfo& currentTrack() const;

    // The classifier's verdict for the current track. Setting it may release
    // an alert that was waiting for it.
    void setContentClass(classifier::ContentClass contentClass);
    [[nodiscard]] std::optional<classifier::ContentClass> contentClass() const;

    // What modules call. Everything else here is policy around this.
    void report(const core::StatusEvent& event);

signals:
    // Forwarded from whichever sink offered the action, so the application
    // layer has one place to listen.
    void manualSearchRequested(const lw::core::TrackInfo& track);
    void artistMuted(const QString& artist);

private:
    [[nodiscard]] bool mayAlert(const Notice& notice) const;
    void deliver(const Notice& notice, NoticeChannel channel);
    void releaseHeldAlert();

    [[nodiscard]] static QString muteKey(const QString& artist);

    QList<IStatusSink*> m_sinks;

    bool m_alertsEnabled = true;
    QSet<QString> m_mutedArtists;

    core::TrackInfo m_currentTrack;
    std::optional<classifier::ContentClass> m_contentClass;

    // Statuses already reported for the current track. A status does not
    // change within a track, so saying it twice says nothing new.
    QSet<int> m_reportedKinds;

    // Alerts already given for the current track, kept apart from the above
    // because an alert may be held back and arrive later.
    QSet<int> m_alertedKinds;

    // An alert that was eligible but arrived before the classification.
    std::optional<Notice> m_heldAlert;
};

}  // namespace lw::notifications
