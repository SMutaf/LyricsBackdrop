#include "app/single_instance.h"

#include "core/account_name.h"

#include <QLocalServer>
#include <QLocalSocket>
#include <QLoggingCategory>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logInstance, "lw.app.instance")

// What a second copy sends. A word rather than nothing, so the protocol can
// grow later without the first version having to be guessed at.
const QByteArray kShowSettings = QByteArrayLiteral("show-settings\n");

// What the installer has a copy send.
const QByteArray kQuit = QByteArrayLiteral("quit\n");

// Long enough for the message to reach the pipe, short enough that a copy
// which is busy starting up does not hold the second one waiting.
constexpr int kWriteTimeoutMs = 200;

}  // namespace

SingleInstance::SingleInstance(QObject* parent)
    : QObject(parent), m_server(std::make_unique<QLocalServer>()) {
    connect(m_server.get(), &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket* client = m_server->nextPendingConnection()) {
            connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);

            // One that goes without a word was a second copy all the same.
            connect(client, &QLocalSocket::disconnected, this, [this, client] {
                hear(client, client->readAll());
            });
            connect(client, &QLocalSocket::readyRead, this, [this, client] {
                if (client->canReadLine()) {
                    hear(client, client->readLine());
                }
            });
            if (client->canReadLine()) {
                hear(client, client->readLine());
            }
        }
    });
}

void SingleInstance::hear(QLocalSocket* client, const QByteArray& message) {
    // Heard once, whatever else comes down the same socket.
    client->disconnect(this);

    if (message == kQuit) {
        // Left open: that it closes is how the other side knows this copy
        // has gone.
        qCInfo(logInstance) << "asked to quit";
        emit quitRequested();
        return;
    }

    qCInfo(logInstance) << "another copy was started";
    client->disconnectFromServer();
    emit secondInstanceStarted();
}

SingleInstance::~SingleInstance() = default;

QString SingleInstance::defaultName() {
    return core::accountName(QStringLiteral("lyricsbackdrop-instance"));
}

QString SingleInstance::name() const {
    return m_name;
}

bool SingleInstance::isPrimary() const {
    return m_primary;
}

bool SingleInstance::claim(const QString& instanceName) {
    m_name = instanceName;

    // Asked first, and the order matters. Whether the name can be listened on
    // says nothing about whether a copy is running: on Windows a second
    // server takes the same name without complaining, so a listen that
    // succeeds would have let a second copy quietly steal it. Whether anybody
    // answers is the only question with a reliable answer.
    if (notifyRunningInstance(instanceName)) {
        qCInfo(logInstance) << "a copy is already running";
        m_primary = false;
        return false;
    }

    // Nobody answered, so anything left under that name is from a copy that
    // was killed.
    QLocalServer::removeServer(instanceName);

    if (!m_server->listen(instanceName)) {
        qCWarning(logInstance) << "could not claim the name:" << m_server->errorString();
        m_primary = false;
        return false;
    }

    m_primary = true;
    return true;
}

bool SingleInstance::notifyRunningInstance(const QString& instanceName, int timeoutMs) {
    QLocalSocket socket;
    socket.connectToServer(instanceName);
    if (!socket.waitForConnected(timeoutMs)) {
        return false;
    }

    // Connecting is the proof that a copy is running, and the only thing the
    // answer here rests on. The copy that is running learns of it from the
    // connection itself, so waiting for it to read the message would mean
    // waiting for it to reach its event loop, which it may be some way from
    // doing while it is still starting up.
    socket.write(kShowSettings);
    socket.flush();
    socket.waitForBytesWritten(kWriteTimeoutMs);
    socket.disconnectFromServer();
    return true;
}

bool SingleInstance::askToQuit(const QString& instanceName, int timeoutMs) {
    QLocalSocket socket;
    socket.connectToServer(instanceName);
    if (!socket.waitForConnected(kWriteTimeoutMs)) {
        return true;
    }

    socket.write(kQuit);
    socket.flush();
    return socket.state() == QLocalSocket::UnconnectedState ||
           socket.waitForDisconnected(timeoutMs);
}

}  // namespace lw::app
