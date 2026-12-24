#include "state/local_socket_state_source.h"

#include "state/state_message.h"

#include <QLocalSocket>
#include <QLoggingCategory>

namespace lw::state {
namespace {

Q_LOGGING_CATEGORY(logStateSource, "lw.state.source")

}  // namespace

LocalSocketStateSource::LocalSocketStateSource(QObject* parent)
    : ILyricsStateSource(parent), m_socket(std::make_unique<QLocalSocket>()) {
    connect(m_socket.get(), &QLocalSocket::connected, this, &LocalSocketStateSource::onConnected);
    connect(
        m_socket.get(), &QLocalSocket::disconnected, this, &LocalSocketStateSource::onDisconnected);
    connect(m_socket.get(), &QLocalSocket::errorOccurred, this, [this] { onDisconnected(); });
    connect(m_socket.get(), &QLocalSocket::readyRead, this, &LocalSocketStateSource::onReadyRead);

    m_reconnectTimer.setSingleShot(true);
    m_reconnectTimer.setInterval(kReconnectIntervalMs);
    connect(&m_reconnectTimer, &QTimer::timeout, this, [this] {
        if (m_running && !m_connected && !m_refused) {
            m_socket->connectToServer(m_socketName);
        }
    });
}

LocalSocketStateSource::~LocalSocketStateSource() {
    m_running = false;
    m_socket->disconnect(this);
    m_socket->abort();
}

LyricsState LocalSocketStateSource::state() const {
    return m_state;
}

bool LocalSocketStateSource::isConnected() const {
    return m_connected;
}

QString LocalSocketStateSource::socketName() const {
    return m_socketName;
}

void LocalSocketStateSource::start(const QString& socketName) {
    m_socketName = socketName;
    m_running = true;
    m_refused = false;
    m_buffer.clear();

    if (m_socket->state() == QLocalSocket::UnconnectedState) {
        m_socket->connectToServer(m_socketName);
    }
}

void LocalSocketStateSource::stop() {
    m_running = false;
    m_reconnectTimer.stop();
    m_socket->abort();
    setConnected(false);
}

void LocalSocketStateSource::onConnected() {
    m_buffer.clear();
    m_reconnectTimer.stop();

    qCInfo(logStateSource) << "connected to" << m_socketName;
    setConnected(true);
}

void LocalSocketStateSource::onDisconnected() {
    const bool wasConnected = m_connected;
    setConnected(false);
    m_buffer.clear();

    if (wasConnected) {
        qCInfo(logStateSource) << "lost the connection to" << m_socketName;
    }

    scheduleReconnect();
}

void LocalSocketStateSource::scheduleReconnect() {
    if (!m_running || m_refused || m_reconnectTimer.isActive()) {
        return;
    }

    m_reconnectTimer.start();
}

void LocalSocketStateSource::onReadyRead() {
    if (m_refused) {
        return;
    }

    m_buffer.append(m_socket->readAll());

    DecodeStatus status = DecodeStatus::Ok;
    const QList<Message> messages = decodeMessages(m_buffer, status);

    for (const Message& message : messages) {
        handleMessage(message);
        if (m_refused) {
            return;
        }
    }

    if (status == DecodeStatus::Corrupt) {
        // There is no way to find where the next message begins, so the
        // connection is dropped and started again from a snapshot.
        qCWarning(logStateSource) << "the stream is unreadable; reconnecting";
        m_buffer.clear();
        m_socket->abort();
        onDisconnected();
    }
}

void LocalSocketStateSource::handleMessage(const Message& message) {
    if (message.type == MessageType::Snapshot && message.version != kProtocolVersion) {
        // The application and the view are updated separately, so this is a
        // situation to report rather than a bug. Guessing at the meaning of
        // the messages would be worse than showing nothing.
        qCWarning(logStateSource) << "the application speaks protocol version" << message.version
                                  << "and this view speaks" << kProtocolVersion;
        m_refused = true;
        m_buffer.clear();
        m_socket->abort();
        setConnected(false);
        emit protocolMismatch(message.version, kProtocolVersion);
        return;
    }

    if (!applyMessage(message, m_state)) {
        return;
    }

    if (message.type == MessageType::Snapshot) {
        // A view rebuilds itself from a snapshot rather than from seven
        // separate signals.
        emit stateReplaced(m_state);
        return;
    }

    StateField field = StateField::Track;
    if (!fieldForMessage(message.type, field)) {
        return;
    }

    switch (field) {
    case StateField::Track:
        emit trackChanged(m_state.track);
        break;
    case StateField::Lyrics:
        emit lyricsChanged(m_state.document);
        break;
    case StateField::ActiveLine:
        emit activeLineChanged(m_state.activeLineIndex);
        break;
    case StateField::Position:
        emit positionChanged(m_state.positionMs);
        break;
    case StateField::Ahead:
        emit aheadChanged(m_state.aheadMs);
        break;
    case StateField::Playback:
        emit playbackStateChanged(m_state.playbackState);
        break;
    case StateField::Status:
        emit statusChanged(m_state.statusMessage, m_state.statusTags);
        break;
    case StateField::Style:
        emit styleChanged(m_state.style);
        break;
    case StateField::Accent:
        emit accentColorChanged(m_state.accentColor);
        break;
    case StateField::Artwork:
        emit artworkChanged(m_state.artworkPath);
        break;
    case StateField::Visibility:
        emit lyricsVisibilityChanged(m_state.lyricsVisible);
        break;
    case StateField::DesktopVisibility:
        emit desktopVisibilityChanged(m_state.desktopVisible);
        break;
    }
}

void LocalSocketStateSource::setConnected(bool connected) {
    if (m_connected == connected) {
        return;
    }

    m_connected = connected;
    emit connectedChanged(m_connected);
}

}  // namespace lw::state
