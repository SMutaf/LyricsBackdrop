#pragma once

#include "core/media_player.h"

#include <QList>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace lw::platform {
class IAutostart;
}  // namespace lw::platform

namespace lw::app {

class Settings;

// What the settings pages need and the settings themselves cannot answer.
//
// A setting is a value the user chose, and `Settings` holds every one of
// them. The pages also have to say which screens this machine has, whether
// this desktop can start the application at login and where it would write
// that, and where the log is. Those are questions about the machine, and
// this is where the pages ask them.
//
// It is also where the first run lives, because the welcome asks two of the
// same questions and is gone for good once they are answered.
//
// Nothing here is applied on closing. Every change takes effect as it is
// made, which is why there is no save button to look for.
class SettingsPage : public QObject {
    Q_OBJECT

    Q_PROPERTY(QStringList availableScreens READ availableScreens NOTIFY screensChanged)
    Q_PROPERTY(bool autostartSupported READ autostartSupported CONSTANT)
    Q_PROPERTY(QString autostartLocation READ autostartLocation CONSTANT)
    Q_PROPERTY(bool firstRun READ isFirstRun NOTIFY firstRunChanged)
    Q_PROPERTY(bool plasmaPluginNeeded READ isPlasmaPluginNeeded CONSTANT)
    Q_PROPERTY(QString logLocation READ logLocation CONSTANT)

    // The players there are to choose from, by id: the ones open now, the
    // ones that have been since the application started, and the ones turned
    // off. And of each its `name`, whether it is `open`, `playing` or `paused`,
    // and whether the song is taken from it now, as `followed`. Apart, so
    // that a player pausing does not make the whole list again.
    Q_PROPERTY(QStringList playerIds READ playerIds NOTIFY playerIdsChanged)
    Q_PROPERTY(QVariantMap players READ players NOTIFY playersChanged)

public:
    SettingsPage(Settings& settings, platform::IAutostart* autostart, QObject* parent = nullptr);
    ~SettingsPage() override;

    [[nodiscard]] QStringList availableScreens() const;
    [[nodiscard]] bool autostartSupported() const;
    [[nodiscard]] QString autostartLocation() const;
    [[nodiscard]] bool isFirstRun() const;
    [[nodiscard]] bool isPlasmaPluginNeeded() const;
    [[nodiscard]] QString logLocation() const;
    [[nodiscard]] QStringList playerIds() const;
    [[nodiscard]] QVariantMap players() const;

    // What the media source says of the players: the ones open, and the id
    // of the one followed.
    void setPlayers(const QList<core::MediaPlayer>& open, const QString& followed);

    // Called from the QML.
    Q_INVOKABLE void finishFirstRun();
    Q_INVOKABLE void openLogFolder() const;

    // The one thing on these pages that nothing here can do: the cache
    // belongs to the lyrics provider, which is wired up elsewhere.
    Q_INVOKABLE void requestClearCache();

signals:
    void screensChanged();
    void firstRunChanged();
    void playerIdsChanged();
    void playersChanged();
    void clearCacheRequested();

private:
    void listPlayers();

    Settings& m_settings;
    platform::IAutostart* m_autostart = nullptr;

    // The names of the players seen since the application started, by id.
    // One that is closed, or turned on again, stays in the list until then:
    // a row gone from under the switch just pressed is no answer to it.
    QMap<QString, QString> m_seen;
    QList<core::MediaPlayer> m_open;
    QString m_followed;

    QStringList m_playerIds;
    QVariantMap m_players;
};

}  // namespace lw::app
