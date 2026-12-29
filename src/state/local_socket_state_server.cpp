#include "state/local_socket_state_server.h"

#include "core/account_name.h"
#include "state/lyrics_state_publisher.h"
#include "state/state_message.h"

#include <QLocalServer>
#include <QLocalSocket>
#include <QLoggingCategory>

namespace lw::state {
namespace {

Q_LOGGING_CATEGORY(logStateServer, "lw.state.server")

}  // namespace

QString LocalSocketStateServer::defaultSocketName() {
    const QString name = QStringLiteral("lyricsbackdrop-state");
#ifdef Q_OS_WIN
    // Pipes here are the whole computer's, and another account may have one.
    return core::accountName(name);
#else
    // Written out in the wallpaper plugin's own settings as well.
    return name;
#endif
}

LocalSocketStateServer::LocalSocketStateServer(const LyricsStatePublisher& publisher,
                                               QObject* parent)
    : QObject(parent), m_publisher(publisher), m_server(std::make_unique<QLocalServer>()) {
    connect(m_server.get(),
            &QLocalServer::newConnection,
            this,
            &LocalSocketStateServer::onNewConnection);

    connect(&m_publisher,
            &LyricsStatePublisher::fieldChanged,
            this,
            &LocalSocketStateServer::onFieldChanged);
}

LocalSocketStateServer::~LocalSocketStateServer() {
    close();
}

bool LocalSocketStateServer::listen(const QString& socketName) {
    close();

    // A process that was killed leaves its socket file behind, and the name
    // would then be taken for good.
    QLocalServer::removeServer(socketName);

    if (!m_server->listen(socketName)) {
        qCWarning(logStateServer) << "could not listen on" << socketName << m_server->errorString();
        return false;
    }

    qCInfo(logStateServer) << "serving state on" << socketName;
    return true;
}

void LocalSocketStateServer::close() {
    const QList<QLocalSocket*> clients = m_clients;
    m_clients.clear();
    for (QLocalSocket* client : clients) {
        client->disconnect(this);
        client->disconnectFromServer();
        client->deleteLater();
    }

    if (m_server->isListening()) {
        m_server->close();
    }

    if (!clients.isEmpty()) {
        emit clientCountChanged(0);
    }
}

bool LocalSocketStateServer::isListening() const {
    return m_server->isListening();
}

QString LocalSocketStateServer::socketName() const {
    return m_server->serverName();
}

int LocalSocketStateServer::clientCount() const {
    return static_cast<int>(m_clients.size());
}

void LocalSocketStateServer::onNewConnection() {
    while (QLocalSocket* client = m_server->nextPendingConnection()) {
        m_clients.append(client);

        connect(client, &QLocalSocket::disconnected, this, [this, client] { dropClient(client); });
        connect(client, &QLocalSocket::errorOccurred, this, [this, client] { dropClient(client); });

        qCInfo(logStateServer) << "a view connected";

        // The whole state first, so a view that starts late is immediately
        // correct rather than waiting for the next line to change.
        send(client, encodeMessage(snapshotMessage(m_publisher.state())));

        emit clientCountChanged(clientCount());
    }
}

void LocalSocketStateServer::onFieldChanged(StateField field, const LyricsState& state) {
    if (m_clients.isEmpty()) {
        return;
    }

    const QByteArray framed = encodeMessage(messageForField(field, state));
    const QList<QLocalSocket*> clients = m_clients;
    for (QLocalSocket* client : clients) {
        send(client, framed);
    }
}

void LocalSocketStateServer::send(QLocalSocket* client, const QByteArray& framed) {
    if (client->state() != QLocalSocket::ConnectedState) {
        return;
    }

    if (client->write(framed) != framed.size()) {
        qCWarning(logStateServer) << "a view fell behind and was dropped";
        dropClient(client);
    }
}

void LocalSocketStateServer::dropClient(QLocalSocket* client) {
    if (m_clients.removeAll(client) == 0) {
        return;
    }

    client->disconnect(this);
    client->deleteLater();

    qCInfo(logStateServer) << "a view disconnected";
    emit clientCountChanged(clientCount());
}

}  // namespace lw::state
