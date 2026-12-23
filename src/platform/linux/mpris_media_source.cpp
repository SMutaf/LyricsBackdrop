#include "platform/linux/mpris_media_source.h"

#include "core/i_clock.h"
#include "core/track_info.h"
#include "platform/linux/mpris_player.h"

#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QLoggingCategory>
#include <QRegularExpression>

#include <algorithm>
#include <utility>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logMpris, "lw.platform.media")

const QString kServicePrefix = QStringLiteral("org.mpris.MediaPlayer2.");
const QString kBusService = QStringLiteral("org.freedesktop.DBus");
const QString kBusPath = QStringLiteral("/org/freedesktop/DBus");

bool isMprisService(const QString& service) {
    return service.startsWith(kServicePrefix);
}

}  // namespace

MprisMediaSource::MprisMediaSource(const core::IClock& clock, QObject* parent)
    : core::IMediaSource(parent), m_clock(clock), m_bus(QDBusConnection::sessionBus()) {
    connect(&m_selector,
            &PlayerSelector::selectedPlayerChanged,
            this,
            &MprisMediaSource::onSelectedPlayerChanged);

    connect(&m_debouncer,
            &core::TrackDebouncer::trackSettled,
            this,
            [this](const core::TrackInfo& track) { emit trackChanged(track); });
}

MprisMediaSource::~MprisMediaSource() = default;

void MprisMediaSource::start() {
    if (m_running) {
        return;
    }

    if (!m_bus.isConnected()) {
        qCWarning(logMpris) << "no session bus available:" << m_bus.lastError().message();
        return;
    }

    m_running = true;

    // Players coming and going are announced by the bus itself, so there is
    // never a reason to scan it again after this.
    const bool connected = m_bus.connect(kBusService,
                                         kBusPath,
                                         kBusService,
                                         QStringLiteral("NameOwnerChanged"),
                                         this,
                                         SLOT(onNameOwnerChanged(QString, QString, QString)));
    if (!connected) {
        qCWarning(logMpris) << "could not subscribe to bus name changes";
    }

    listExistingPlayers();
}

void MprisMediaSource::stop() {
    if (!m_running) {
        return;
    }
    m_running = false;

    m_bus.disconnect(kBusService,
                     kBusPath,
                     kBusService,
                     QStringLiteral("NameOwnerChanged"),
                     this,
                     SLOT(onNameOwnerChanged(QString, QString, QString)));

    for (auto player = m_players.cbegin(); player != m_players.cend(); ++player) {
        m_selector.removePlayer(player->first);
    }
    m_players.clear();

    m_publishedState = core::PlaybackState::Stopped;
    m_debouncer.reset();
}

bool MprisMediaSource::isRunning() const {
    return m_running;
}

void MprisMediaSource::setPreferredPlayer(const QString& service) {
    m_selector.setPreferredPlayer(service);
}

QString MprisMediaSource::preferredPlayer() const {
    return m_selector.preferredPlayer();
}

QStringList MprisMediaSource::availablePlayers() const {
    return m_selector.players();
}

QString MprisMediaSource::selectedPlayer() const {
    return m_selector.selectedPlayer();
}

QString MprisMediaSource::applicationOf(const QString& service) {
    static const QRegularExpression instance(QStringLiteral("\\.instance[^.]*$"));

    QString application = service;
    if (application.startsWith(kServicePrefix)) {
        application.remove(0, kServicePrefix.size());
    }
    return application.remove(instance);
}

QList<core::MediaPlayer> MprisMediaSource::players() const {
    QList<core::MediaPlayer> found;
    for (const auto& [service, player] : m_players) {
        const QString id = applicationOf(service);
        const auto same = std::find_if(
            found.begin(), found.end(), [&id](const core::MediaPlayer& each) { return each.id == id; });
        if (same != found.end()) {
            if (player->state() == core::PlaybackState::Playing) {
                same->state = player->state();
            }
            continue;
        }

        // What it calls itself, once it has said so.
        QString name = player->track().sourceApp;
        if (name.isEmpty()) {
            name = id;
        }
        found.append({id, name, player->state()});
    }
    return found;
}

QString MprisMediaSource::followedPlayer() const {
    return m_selector.applicationOf(m_selector.selectedPlayer());
}

void MprisMediaSource::setIgnoredPlayers(const QStringList& ids) {
    m_selector.setIgnoredApplications(ids);
}

void MprisMediaSource::onNameOwnerChanged(const QString& service,
                                          const QString& oldOwner,
                                          const QString& newOwner) {
    if (!m_running || !isMprisService(service)) {
        return;
    }

    if (oldOwner.isEmpty() && !newOwner.isEmpty()) {
        addPlayer(service);
    } else if (!oldOwner.isEmpty() && newOwner.isEmpty()) {
        removePlayer(service);
    }
}

void MprisMediaSource::listExistingPlayers() {
    QDBusPendingReply<QStringList> reply =
        m_bus.interface()->asyncCall(QStringLiteral("ListNames"));

    auto* watcher = new QDBusPendingCallWatcher(reply, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](auto* finished) {
        finished->deleteLater();
        const QDBusPendingReply<QStringList> names = *finished;
        if (names.isError()) {
            qCWarning(logMpris) << "could not list bus names:" << names.error().message();
            return;
        }

        if (!m_running) {
            return;
        }

        for (const QString& service : names.value()) {
            if (isMprisService(service)) {
                addPlayer(service);
            }
        }
    });
}

void MprisMediaSource::addPlayer(const QString& service) {
    if (m_players.contains(service)) {
        return;
    }

    qCInfo(logMpris) << "player appeared:" << service;

    auto player = std::make_unique<MprisPlayer>(m_bus, service);
    connect(
        player.get(), &MprisPlayer::stateChanged, this, &MprisMediaSource::onPlayerStateChanged);
    connect(
        player.get(), &MprisPlayer::trackChanged, this, &MprisMediaSource::onPlayerTrackChanged);
    connect(player.get(),
            &MprisPlayer::artworkChanged,
            this,
            &MprisMediaSource::onPlayerArtworkChanged);
    connect(player.get(),
            &MprisPlayer::positionSampled,
            this,
            &MprisMediaSource::onPlayerPositionSampled);

    MprisPlayer* raw = player.get();
    m_players.emplace(service, std::move(player));
    m_selector.addPlayer(service, applicationOf(service));
    emit playersChanged();

    // Reading the properties after registering means the first answer already
    // goes through the selection rules.
    raw->refresh();
}

void MprisMediaSource::removePlayer(const QString& service) {
    if (m_players.erase(service) == 0) {
        return;
    }

    qCInfo(logMpris) << "player disappeared:" << service;
    m_selector.removePlayer(service);
    emit playersChanged();
}

void MprisMediaSource::onSelectedPlayerChanged(const QString& service) {
    qCInfo(logMpris) << "following:" << (service.isEmpty() ? QStringLiteral("(none)") : service);

    // Only the followed player samples its position, so switching player also
    // moves that cost.
    for (const auto& [name, player] : m_players) {
        player->setPositionPollingEnabled(name == service);
    }

    publishSelectedPlayer();
    emit playersChanged();
}

void MprisMediaSource::onPlayerStateChanged(const QString& service, core::PlaybackState state) {
    m_selector.setPlayerState(service, state, m_clock.nowMs());
    emit playersChanged();

    // The selector may have switched away from this player, in which case it
    // has already published everything that matters.
    if (service != m_selector.selectedPlayer()) {
        return;
    }

    if (state != m_publishedState) {
        m_publishedState = state;
        emit playbackStateChanged(state);
    }
}

void MprisMediaSource::onPlayerArtworkChanged(const QString& service, const QByteArray& imageData) {
    if (service != m_selector.selectedPlayer()) {
        return;
    }

    emit artworkChanged(imageData);
}

void MprisMediaSource::onPlayerTrackChanged(const QString& service, const core::TrackInfo& track) {
    if (service != m_selector.selectedPlayer()) {
        return;
    }

    m_debouncer.submit(track);
}

void MprisMediaSource::onPlayerPositionSampled(const QString& service, qint64 positionMs) {
    if (service != m_selector.selectedPlayer()) {
        return;
    }

    emit positionUpdated(positionMs, m_clock.nowMs());
}

MprisPlayer* MprisMediaSource::selected() const {
    const auto player = m_players.find(m_selector.selectedPlayer());
    return player == m_players.end() ? nullptr : player->second.get();
}

void MprisMediaSource::publishSelectedPlayer() {
    MprisPlayer* player = selected();

    if (player == nullptr) {
        // Nothing is being followed any more. Report it rather than leaving
        // the previous track on screen.
        m_debouncer.submit(core::TrackInfo{});
        if (m_publishedState != core::PlaybackState::Stopped) {
            m_publishedState = core::PlaybackState::Stopped;
            emit playbackStateChanged(m_publishedState);
        }
        return;
    }

    m_debouncer.submit(player->track());

    if (player->state() != m_publishedState) {
        m_publishedState = player->state();
        emit playbackStateChanged(m_publishedState);
    }

    player->samplePosition();
}

}  // namespace lw::platform
