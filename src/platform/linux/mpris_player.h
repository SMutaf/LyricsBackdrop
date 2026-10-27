#pragma once

#include "core/enums.h"
#include "core/track_info.h"

#include <QByteArray>
#include <QDBusConnection>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariant>
#include <QtGlobal>

namespace lw::platform {

// Proxy for a single player on the session bus, speaking the MPRIS
// specification: the properties live on `org.mpris.MediaPlayer2.Player` at
// `/org/mpris/MediaPlayer2`, and changes arrive through the standard
// PropertiesChanged signal.
//
// Metadata and playback status are pushed by the player. The position is not:
// MPRIS offers no notification for it, so it is sampled once a second while
// the application is actually following this player, and immediately whenever
// the player reports a seek. Nothing else here polls.
//
// QtDBus delivers its signals on the thread that owns the connection, so no
// marshaling is needed in this backend.
class MprisPlayer : public QObject {
    Q_OBJECT

public:
    // Interval of the position sampling required by the MPRIS specification,
    // which has no change notification for the position.
    static constexpr int kPositionPollMs = 1000;

    MprisPlayer(const QDBusConnection& bus, QString service, QObject* parent = nullptr);

    [[nodiscard]] const QString& service() const;
    [[nodiscard]] core::PlaybackState state() const;
    [[nodiscard]] const core::TrackInfo& track() const;

    // Only the player the application follows samples its position, so an
    // unfollowed player costs nothing while it plays.
    void setPositionPollingEnabled(bool enabled);
    [[nodiscard]] bool isPositionPollingEnabled() const;

    // Asks the player for everything it currently knows. Answers arrive
    // through the signals below.
    void refresh();

    // Requests a single position sample, independently of the poll timer.
    void samplePosition();

signals:
    void stateChanged(const QString& service, lw::core::PlaybackState state);
    void trackChanged(const QString& service, const lw::core::TrackInfo& track);
    void positionSampled(const QString& service, qint64 positionMs);

    // The album art, as the bytes of the file the player pointed at, or
    // empty when there is none to be had.
    void artworkChanged(const QString& service, const QByteArray& imageData);

private slots:
    void onPropertiesChanged(const QString& interfaceName,
                             const QVariantMap& changed,
                             const QStringList& invalidated);
    void onSeeked(qint64 positionUs);

private:
    void applyPlayerProperties(const QVariantMap& properties);
    void readArtwork(const QString& artUrl);
    void requestIdentity();
    void updatePollTimer();

    QDBusConnection m_bus;
    QString m_service;

    // The last art the player pointed at, so the same one is not read twice.
    QString m_artUrl;
    core::PlaybackState m_state = core::PlaybackState::Stopped;
    core::TrackInfo m_track;
    QTimer m_positionTimer;
    bool m_pollingEnabled = false;
};

}  // namespace lw::platform
