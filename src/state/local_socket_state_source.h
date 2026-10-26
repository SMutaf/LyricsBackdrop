#pragma once

#include "state/i_lyrics_state_source.h"
#include "state/lyrics_state.h"

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTimer>

#include <memory>

class QLocalSocket;

namespace lw::state {

struct Message;

// The stream as a view in another process sees it.
//
// It reconnects on its own, because the two processes start and stop
// independently: the desktop shell outlives the application, and the
// application may be restarted while the plugin keeps running. A view
// therefore never has to know whether the application is up, only whether the
// state it holds is live.
class LocalSocketStateSource final : public ILyricsStateSource {
    Q_OBJECT

public:
    // Long enough not to spin on a missing application, short enough that
    // starting the application feels immediate.
    static constexpr int kReconnectIntervalMs = 2000;

    explicit LocalSocketStateSource(QObject* parent = nullptr);
    ~LocalSocketStateSource() override;

    [[nodiscard]] LyricsState state() const override;
    [[nodiscard]] bool isConnected() const override;

    // Begins connecting, and keeps trying until stop() is called.
    void start(const QString& socketName);
    void stop();

    [[nodiscard]] QString socketName() const;

signals:
    // The application speaks a protocol this view does not understand. The
    // two are updated separately, so this is a situation to report rather
    // than a bug: nothing further is read from the connection.
    void protocolMismatch(int theirVersion, int ourVersion);

private:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void handleMessage(const Message& message);
    void setConnected(bool connected);
    void scheduleReconnect();

    std::unique_ptr<QLocalSocket> m_socket;
    QTimer m_reconnectTimer;
    QString m_socketName;
    QByteArray m_buffer;
    LyricsState m_state;

    bool m_running = false;
    bool m_connected = false;

    // Set when the versions disagree, so the connection is not read any
    // further and not retried in a loop.
    bool m_refused = false;
};

}  // namespace lw::state
