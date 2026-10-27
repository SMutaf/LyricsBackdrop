#include "platform/linux/mpris_player.h"

#include <QByteArray>
#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QFile>
#include <QLoggingCategory>
#include <QUrl>
#include <QVariant>

#include <utility>

namespace lw::platform {
namespace {

// Album art is a cover, not a photograph. A player that points at something
// larger is pointing at something else.
constexpr qint64 kMaxArtworkBytes = 8 * 1024 * 1024;

Q_LOGGING_CATEGORY(logMpris, "lw.platform.media")

const QString kObjectPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString kRootInterface = QStringLiteral("org.mpris.MediaPlayer2");
const QString kPlayerInterface = QStringLiteral("org.mpris.MediaPlayer2.Player");
const QString kPropertiesInterface = QStringLiteral("org.freedesktop.DBus.Properties");

core::PlaybackState toPlaybackState(const QString& status) {
    if (status == QStringLiteral("Playing")) {
        return core::PlaybackState::Playing;
    }
    if (status == QStringLiteral("Paused")) {
        return core::PlaybackState::Paused;
    }
    return core::PlaybackState::Stopped;
}

// D-Bus containers arrive as QDBusArgument when they were not demarshalled
// eagerly, which is the usual case for the variants inside a property map.
QVariantMap toVariantMap(const QVariant& value) {
    if (value.canConvert<QVariantMap>()) {
        return value.toMap();
    }
    if (value.canConvert<QDBusArgument>()) {
        return qdbus_cast<QVariantMap>(value);
    }
    return {};
}

QStringList toStringList(const QVariant& value) {
    if (value.canConvert<QStringList>()) {
        return value.toStringList();
    }
    if (value.canConvert<QDBusArgument>()) {
        return qdbus_cast<QStringList>(value);
    }
    return {};
}

QVariant unwrap(const QVariant& value) {
    return value.canConvert<QDBusVariant>() ? value.value<QDBusVariant>().variant() : value;
}

// Microseconds are the unit MPRIS uses for both lengths and positions.
qint64 microsecondsToMs(const QVariant& value) {
    bool ok = false;
    const qlonglong microseconds = value.toLongLong(&ok);
    if (!ok || microseconds <= 0) {
        return 0;
    }
    return static_cast<qint64>(microseconds / 1000);
}

}  // namespace

MprisPlayer::MprisPlayer(const QDBusConnection& bus, QString service, QObject* parent)
    : QObject(parent), m_bus(bus), m_service(std::move(service)) {
    m_positionTimer.setInterval(kPositionPollMs);
    m_positionTimer.setTimerType(Qt::CoarseTimer);
    connect(&m_positionTimer, &QTimer::timeout, this, &MprisPlayer::samplePosition);

    const bool propertiesConnected =
        m_bus.connect(m_service,
                      kObjectPath,
                      kPropertiesInterface,
                      QStringLiteral("PropertiesChanged"),
                      this,
                      SLOT(onPropertiesChanged(QString, QVariantMap, QStringList)));
    if (!propertiesConnected) {
        qCWarning(logMpris) << "could not subscribe to property changes of" << m_service;
    }

    // MPRIS players announce seeks, which is what keeps a jump from waiting
    // for the next position sample.
    const bool seekedConnected = m_bus.connect(m_service,
                                               kObjectPath,
                                               kPlayerInterface,
                                               QStringLiteral("Seeked"),
                                               this,
                                               SLOT(onSeeked(qint64)));
    if (!seekedConnected) {
        qCWarning(logMpris) << "could not subscribe to seeks of" << m_service;
    }

    requestIdentity();
}

const QString& MprisPlayer::service() const {
    return m_service;
}

core::PlaybackState MprisPlayer::state() const {
    return m_state;
}

const core::TrackInfo& MprisPlayer::track() const {
    return m_track;
}

void MprisPlayer::setPositionPollingEnabled(bool enabled) {
    if (m_pollingEnabled == enabled) {
        return;
    }

    m_pollingEnabled = enabled;
    updatePollTimer();

    if (enabled) {
        samplePosition();
    }
}

bool MprisPlayer::isPositionPollingEnabled() const {
    return m_pollingEnabled;
}

void MprisPlayer::refresh() {
    QDBusMessage request = QDBusMessage::createMethodCall(
        m_service, kObjectPath, kPropertiesInterface, QStringLiteral("GetAll"));
    request.setArguments({kPlayerInterface});

    auto* watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](auto* finished) {
        finished->deleteLater();
        const QDBusPendingReply<QVariantMap> reply = *finished;
        if (reply.isError()) {
            qCDebug(logMpris) << "could not read properties of" << m_service
                              << reply.error().message();
            return;
        }
        applyPlayerProperties(reply.value());
    });
}

void MprisPlayer::samplePosition() {
    QDBusMessage request = QDBusMessage::createMethodCall(
        m_service, kObjectPath, kPropertiesInterface, QStringLiteral("Get"));
    request.setArguments({kPlayerInterface, QStringLiteral("Position")});

    auto* watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](auto* finished) {
        finished->deleteLater();
        const QDBusPendingReply<QVariant> reply = *finished;
        if (reply.isError()) {
            qCDebug(logMpris) << "could not read the position of" << m_service
                              << reply.error().message();
            return;
        }
        emit positionSampled(m_service, microsecondsToMs(unwrap(reply.value())));
    });
}

void MprisPlayer::onPropertiesChanged(const QString& interfaceName,
                                      const QVariantMap& changed,
                                      const QStringList& invalidated) {
    if (interfaceName != kPlayerInterface) {
        return;
    }

    applyPlayerProperties(changed);

    // A player that invalidates rather than sends its properties is asking to
    // be queried again.
    if (invalidated.contains(QStringLiteral("Metadata")) ||
        invalidated.contains(QStringLiteral("PlaybackStatus"))) {
        refresh();
    }
}

void MprisPlayer::onSeeked(qint64 positionUs) {
    emit positionSampled(m_service, positionUs <= 0 ? 0 : positionUs / 1000);
}

void MprisPlayer::applyPlayerProperties(const QVariantMap& properties) {
    if (properties.contains(QStringLiteral("Metadata"))) {
        const QVariantMap metadata =
            toVariantMap(unwrap(properties.value(QStringLiteral("Metadata"))));

        core::TrackInfo track = m_track;
        track.title = unwrap(metadata.value(QStringLiteral("xesam:title"))).toString();
        track.album = unwrap(metadata.value(QStringLiteral("xesam:album"))).toString();
        track.durationMs = microsecondsToMs(unwrap(metadata.value(QStringLiteral("mpris:length"))));

        // xesam:artist is a list; the first entry is the primary artist. The
        // raw value is kept, because cleaning names up belongs to the lyrics
        // module.
        const QStringList artists =
            toStringList(unwrap(metadata.value(QStringLiteral("xesam:artist"))));
        track.artist = artists.isEmpty() ? QString{} : artists.constFirst();
        if (track.artist.isEmpty()) {
            const QStringList albumArtists =
                toStringList(unwrap(metadata.value(QStringLiteral("xesam:albumArtist"))));
            track.artist = albumArtists.isEmpty() ? QString{} : albumArtists.constFirst();
        }

        if (track != m_track) {
            m_track = track;
            emit trackChanged(m_service, m_track);
        }

        readArtwork(unwrap(metadata.value(QStringLiteral("mpris:artUrl"))).toString());
    }

    if (properties.contains(QStringLiteral("PlaybackStatus"))) {
        const core::PlaybackState state =
            toPlaybackState(unwrap(properties.value(QStringLiteral("PlaybackStatus"))).toString());
        if (state != m_state) {
            m_state = state;
            updatePollTimer();
            emit stateChanged(m_service, m_state);
        }
    }

    if (properties.contains(QStringLiteral("Position"))) {
        emit positionSampled(
            m_service, microsecondsToMs(unwrap(properties.value(QStringLiteral("Position")))));
    }
}

void MprisPlayer::readArtwork(const QString& artUrl) {
    if (artUrl == m_artUrl) {
        return;
    }
    m_artUrl = artUrl;

    // Players point at a file far more often than not, usually one they have
    // just written into a cache directory. A picture somewhere on the web is
    // left alone: fetching it would be a network request this class has no
    // business making, and the lyrics do not depend on it.
    const QUrl url(artUrl);
    if (artUrl.isEmpty() || !url.isLocalFile()) {
        emit artworkChanged(m_service, {});
        return;
    }

    QFile file(url.toLocalFile());
    if (!file.open(QIODevice::ReadOnly) || file.size() > kMaxArtworkBytes) {
        emit artworkChanged(m_service, {});
        return;
    }

    emit artworkChanged(m_service, file.readAll());
}

void MprisPlayer::requestIdentity() {
    QDBusMessage request = QDBusMessage::createMethodCall(
        m_service, kObjectPath, kPropertiesInterface, QStringLiteral("Get"));
    request.setArguments({kRootInterface, QStringLiteral("Identity")});

    auto* watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](auto* finished) {
        finished->deleteLater();
        const QDBusPendingReply<QVariant> reply = *finished;

        // The identity is the player's own display name, which is exactly what
        // the classifier and the tray tooltip want. Without it the bus name
        // suffix is the next best thing.
        QString identity;
        if (!reply.isError()) {
            identity = unwrap(reply.value()).toString();
        }
        if (identity.isEmpty()) {
            identity = m_service.section(QLatin1Char('.'), -1);
        }

        if (identity == m_track.sourceApp) {
            return;
        }

        m_track.sourceApp = identity;
        if (!m_track.isEmpty()) {
            emit trackChanged(m_service, m_track);
        }
    });
}

void MprisPlayer::updatePollTimer() {
    const bool shouldPoll = m_pollingEnabled && m_state == core::PlaybackState::Playing;
    if (shouldPoll == m_positionTimer.isActive()) {
        return;
    }

    if (shouldPoll) {
        m_positionTimer.start();
    } else {
        m_positionTimer.stop();
    }
}

}  // namespace lw::platform
