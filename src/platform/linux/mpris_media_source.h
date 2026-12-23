#pragma once

#include "core/i_media_source.h"
#include "core/track_debouncer.h"
#include "platform/player_selector.h"

#include <QByteArray>
#include <QDBusConnection>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <map>
#include <memory>

namespace lw::core {
class IClock;
}  // namespace lw::core

namespace lw::platform {

class MprisPlayer;

// Media source for Linux desktops, built on MPRIS: every player that follows
// the specification registers a bus name starting with
// `org.mpris.MediaPlayer2.` on the session bus, and the application follows
// one of them at a time.
//
// Players appearing and disappearing is tracked through NameOwnerChanged, so
// nothing scans the bus repeatedly. Which player is followed is decided by
// PlayerSelector; see that class for the rules.
//
// QtDBus delivers its signals on the thread that owns the connection, so
// unlike the Windows backend this one has nothing to marshal.
class MprisMediaSource final : public core::IMediaSource {
    Q_OBJECT

public:
    // The clock stamps the position samples. It must outlive this object.
    explicit MprisMediaSource(const core::IClock& clock, QObject* parent = nullptr);
    ~MprisMediaSource() override;

    // Starting twice, or stopping without having started, is harmless.
    void start() override;
    void stop() override;

    [[nodiscard]] bool isRunning() const;

    // The player chosen in settings, as a bus name. Empty means the selection
    // rules decide.
    void setPreferredPlayer(const QString& service);
    [[nodiscard]] QString preferredPlayer() const;

    // Bus names of the players currently on the session bus.
    [[nodiscard]] QStringList availablePlayers() const;

    [[nodiscard]] QString selectedPlayer() const;

    // For the settings a player is its application: the bus name without what
    // all of them begin with, and without the number a browser adds to it
    // afresh every time it is started.
    [[nodiscard]] static QString applicationOf(const QString& service);

    [[nodiscard]] QList<core::MediaPlayer> players() const override;
    [[nodiscard]] QString followedPlayer() const override;
    void setIgnoredPlayers(const QStringList& ids) override;

private slots:
    void onNameOwnerChanged(const QString& service,
                            const QString& oldOwner,
                            const QString& newOwner);

private:
    void listExistingPlayers();
    void addPlayer(const QString& service);
    void removePlayer(const QString& service);

    void onSelectedPlayerChanged(const QString& service);
    void onPlayerStateChanged(const QString& service, core::PlaybackState state);
    void onPlayerTrackChanged(const QString& service, const core::TrackInfo& track);
    void onPlayerArtworkChanged(const QString& service, const QByteArray& imageData);
    void onPlayerPositionSampled(const QString& service, qint64 positionMs);

    [[nodiscard]] MprisPlayer* selected() const;
    void publishSelectedPlayer();

    const core::IClock& m_clock;
    QDBusConnection m_bus;
    PlayerSelector m_selector;
    core::TrackDebouncer m_debouncer;
    // Ordered, so iteration over the players is reproducible.
    std::map<QString, std::unique_ptr<MprisPlayer>> m_players;

    bool m_running = false;
    core::PlaybackState m_publishedState = core::PlaybackState::Stopped;
};

}  // namespace lw::platform
