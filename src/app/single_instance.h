#pragma once

#include <QObject>
#include <QString>

#include <memory>

class QByteArray;
class QLocalServer;
class QLocalSocket;

namespace lw::app {

// Keeps one copy of the application running.
//
// Starting it a second time should open the settings of the copy already
// running, not add another set of lyrics to the desktop. The second copy
// says so down a socket and then exits, which also makes the launcher icon
// do something useful rather than nothing.
class SingleInstance : public QObject {
    Q_OBJECT

public:
    explicit SingleInstance(QObject* parent = nullptr);
    ~SingleInstance() override;

    // The name the application goes by, which is this account's own: two people
    // signed in to one computer can each have a copy.
    [[nodiscard]] static QString defaultName();

    // Claims the name. False means another copy already holds it, and
    // notifyRunningInstance() is what to do next.
    [[nodiscard]] bool claim(const QString& name);

    // Tells the copy that is running to show itself. False means nothing
    // answered, which usually means a crash left the name behind.
    [[nodiscard]] static bool notifyRunningInstance(const QString& name, int timeoutMs = 1000);

    // Asks the copy that is running to quit, and waits for it to be on its
    // way out. True when none is left, one that never ran included.
    //
    // For the installer, which cannot replace files that are in use. Closing
    // the window would not do: the application goes on without one.
    [[nodiscard]] static bool askToQuit(const QString& name, int timeoutMs = 5000);

    [[nodiscard]] bool isPrimary() const;
    [[nodiscard]] QString name() const;

signals:
    // Another copy was started and asked for the settings to be shown.
    void secondInstanceStarted();

    // The installer wants the files.
    void quitRequested();

private:
    void hear(QLocalSocket* client, const QByteArray& message);

    std::unique_ptr<QLocalServer> m_server;
    QString m_name;
    bool m_primary = false;
};

}  // namespace lw::app
