#pragma once

#include "core/enums.h"

#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace lw::platform {

// Decides which media player the application follows when several are running
// at the same time.
//
// Only the MPRIS backend needs this: on Windows the system picks the current
// session itself. It is deliberately free of any D-Bus dependency, so the
// rules are plain logic that can be tested on every platform.
//
// The rules, in order:
//   1. A player the user chose in settings is used and nothing else, even
//      while it is idle. If it is not running, nothing is followed.
//   2. Otherwise the player that is currently playing.
//   3. If several are playing, the one that started playing most recently.
//   4. If none is playing, the previous choice is kept, so lyrics do not
//      disappear the moment the music is paused.
//
// Two players can report the same start timestamp, in which case rule 3 has
// nothing to go on and the first bus name in alphabetical order is taken. Any
// rule would do there; what matters is that the answer follows from the
// current state alone, rather than from the order the updates arrived in.
class PlayerSelector : public QObject {
    Q_OBJECT

public:
    explicit PlayerSelector(QObject* parent = nullptr);

    // Players are identified by their bus name. Adding a player that is
    // already known does nothing.
    void addPlayer(const QString& player);
    void removePlayer(const QString& player);

    [[nodiscard]] bool hasPlayer(const QString& player) const;

    // Alphabetically ordered, so callers and tests see a stable sequence.
    [[nodiscard]] QStringList players() const;

    // `nowMs` is a monotonic timestamp. It is only recorded when a player
    // starts playing, which is what makes "most recently started" mean the
    // beginning of the current stretch of playback rather than the last
    // update received.
    void setPlayerState(const QString& player, core::PlaybackState state, qint64 nowMs);

    [[nodiscard]] core::PlaybackState playerState(const QString& player) const;

    // An empty string returns to automatic selection.
    void setPreferredPlayer(const QString& player);
    [[nodiscard]] QString preferredPlayer() const;

    // The player to follow, or an empty string when there is none.
    [[nodiscard]] QString selectedPlayer() const;

signals:
    void selectedPlayerChanged(const QString& player);

private:
    struct Entry {
        core::PlaybackState state = core::PlaybackState::Stopped;
        qint64 startedPlayingAtMs = 0;
    };

    void reselect();
    [[nodiscard]] QString chooseAutomatically() const;

    // QMap keeps the players ordered by bus name, which is what makes the
    // tie-breaking reproducible.
    QMap<QString, Entry> m_players;
    QString m_preferred;
    QString m_selected;
};

}  // namespace lw::platform
