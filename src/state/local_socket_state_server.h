#pragma once

#include "state/lyrics_state.h"

#include <QList>
#include <QObject>
#include <QString>

#include <memory>

class QLocalServer;
class QLocalSocket;

namespace lw::state {

class LyricsStatePublisher;

// Serves the state over a local socket, for a view that runs in another
// process: on KDE the view is a wallpaper plugin inside the desktop shell,
// which the application cannot reach any other way.
//
// Every client is sent the whole state the moment it connects and then only
// what changes, so a plugin that starts late, or restarts with the shell,
// finds itself up to date without the application having to notice.
class LocalSocketStateServer : public QObject {
    Q_OBJECT

public:
    // The name the view connects to. One fixed name, because there is one
    // application and the view has to be able to find it.
    [[nodiscard]] static QString defaultSocketName();

    // The publisher must outlive this object.
    explicit LocalSocketStateServer(const LyricsStatePublisher& publisher,
                                    QObject* parent = nullptr);
    ~LocalSocketStateServer() override;

    // A socket left behind by a crash would otherwise keep the name taken, so
    // listening removes a stale one first.
    [[nodiscard]] bool listen(const QString& socketName);
    void close();

    [[nodiscard]] bool isListening() const;
    [[nodiscard]] QString socketName() const;
    [[nodiscard]] int clientCount() const;

signals:
    void clientCountChanged(int count);

private:
    void onNewConnection();
    void onFieldChanged(StateField field, const LyricsState& state);
    void send(QLocalSocket* client, const QByteArray& framed);
    void dropClient(QLocalSocket* client);

    const LyricsStatePublisher& m_publisher;
    std::unique_ptr<QLocalServer> m_server;

    // Sockets are owned by the server object through Qt parentage; this only
    // records which ones are still usable.
    QList<QLocalSocket*> m_clients;
};

}  // namespace lw::state
