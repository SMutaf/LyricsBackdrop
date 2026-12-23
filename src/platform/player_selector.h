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
// It is deliberately free of any platform call, so the rules are plain logic
// that can be tested everywhere.
//
// The rules, in order:
//   1. A player of an application the user has turned off is never followed.
//   2. A player asked for by name is used and nothing else, even while it is
//      idle. If it is not running, nothing is followed.
//   3. Otherwise a player that is playing: the one the system itself holds to
//      be the current one, where it has such a thing and that one is playing,
//      and else the one that started playing most recently.
//   4. If none is playing, the system's current one, and where it has none
//      the previous choice, so lyrics do not disappear the moment the music
//      is paused.
//   5. Where the system's current one is turned off and there is no previous
//      choice, the first of the others: with nothing turned off the system
//      would have shown a paused player too.
//
// Two players can report the same start timestamp, in which case rule 3 has
// nothing to go on and the first name in alphabetical order is taken. Any
// rule would do there; what matters is that the answer follows from the
// current state alone, rather than from the order the updates arrived in.
class PlayerSelector : public QObject {
    Q_OBJECT

public:
    explicit PlayerSelector(QObject* parent = nullptr);

    // A player is told from the others by a name of its own, a bus name for
    // one, and belongs to an application, which can have several and is what
    // the user turns off. Without one named it is its own application. Adding
    // a player that is already known does nothing.
    void addPlayer(const QString& player, const QString& application = {});
    void removePlayer(const QString& player);

    [[nodiscard]] bool hasPlayer(const QString& player) const;

    // Alphabetically ordered, so callers and tests see a stable sequence.
    [[nodiscard]] QStringList players() const;

    // The application of a player that is known, or an empty string.
    [[nodiscard]] QString applicationOf(const QString& player) const;

    // `nowMs` is a monotonic timestamp. It is only recorded when a player
    // starts playing, which is what makes "most recently started" mean the
    // beginning of the current stretch of playback rather than the last
    // update received.
    void setPlayerState(const QString& player, core::PlaybackState state, qint64 nowMs);

    [[nodiscard]] core::PlaybackState playerState(const QString& player) const;

    // An empty string returns to automatic selection.
    void setPreferredPlayer(const QString& player);
    [[nodiscard]] QString preferredPlayer() const;

    // The applications turned off, whether or not they are running.
    void setIgnoredApplications(const QStringList& applications);
    [[nodiscard]] QStringList ignoredApplications() const;

    // The application the system holds to be the current one, or an empty
    // string where there is none or the system has no opinion.
    void setSystemChoice(const QString& application);

    // The player to follow, or an empty string when there is none.
    [[nodiscard]] QString selectedPlayer() const;

signals:
    void selectedPlayerChanged(const QString& player);

private:
    struct Entry {
        QString application;
        core::PlaybackState state = core::PlaybackState::Stopped;
        qint64 startedPlayingAtMs = 0;
    };

    void reselect();
    [[nodiscard]] QString choose() const;
    [[nodiscard]] QString chooseAutomatically() const;
    [[nodiscard]] bool isAllowed(const QString& player) const;

    // QMap keeps the players ordered by name, which is what makes the
    // tie-breaking reproducible.
    QMap<QString, Entry> m_players;
    QString m_preferred;
    QStringList m_ignored;
    QString m_systemChoice;
    QString m_selected;
};

}  // namespace lw::platform
