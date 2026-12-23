#include "platform/player_selector.h"

namespace lw::platform {

PlayerSelector::PlayerSelector(QObject* parent) : QObject(parent) {}

void PlayerSelector::addPlayer(const QString& player, const QString& application) {
    if (player.isEmpty() || m_players.contains(player)) {
        return;
    }

    Entry entry;
    entry.application = application.isEmpty() ? player : application;
    m_players.insert(player, entry);
    reselect();
}

void PlayerSelector::removePlayer(const QString& player) {
    if (m_players.remove(player) == 0) {
        return;
    }

    reselect();
}

bool PlayerSelector::hasPlayer(const QString& player) const {
    return m_players.contains(player);
}

QStringList PlayerSelector::players() const {
    return m_players.keys();
}

QString PlayerSelector::applicationOf(const QString& player) const {
    const auto entry = m_players.constFind(player);
    return entry == m_players.constEnd() ? QString{} : entry->application;
}

void PlayerSelector::setPlayerState(const QString& player,
                                    core::PlaybackState state,
                                    qint64 nowMs) {
    const auto entry = m_players.find(player);
    if (entry == m_players.end() || entry->state == state) {
        return;
    }

    const bool startedPlaying = state == core::PlaybackState::Playing;
    entry->state = state;
    if (startedPlaying) {
        entry->startedPlayingAtMs = nowMs;
    }

    reselect();
}

core::PlaybackState PlayerSelector::playerState(const QString& player) const {
    const auto entry = m_players.constFind(player);
    return entry == m_players.constEnd() ? core::PlaybackState::Stopped : entry->state;
}

void PlayerSelector::setPreferredPlayer(const QString& player) {
    if (m_preferred == player) {
        return;
    }

    m_preferred = player;
    reselect();
}

QString PlayerSelector::preferredPlayer() const {
    return m_preferred;
}

void PlayerSelector::setIgnoredApplications(const QStringList& applications) {
    if (m_ignored == applications) {
        return;
    }

    m_ignored = applications;
    reselect();
}

QStringList PlayerSelector::ignoredApplications() const {
    return m_ignored;
}

void PlayerSelector::setSystemChoice(const QString& application) {
    if (m_systemChoice == application) {
        return;
    }

    m_systemChoice = application;
    reselect();
}

QString PlayerSelector::selectedPlayer() const {
    return m_selected;
}

void PlayerSelector::reselect() {
    const QString chosen = choose();
    if (chosen == m_selected) {
        return;
    }

    m_selected = chosen;
    emit selectedPlayerChanged(m_selected);
}

bool PlayerSelector::isAllowed(const QString& player) const {
    const auto entry = m_players.constFind(player);
    return entry != m_players.constEnd() && !m_ignored.contains(entry->application);
}

QString PlayerSelector::choose() const {
    if (!m_preferred.isEmpty()) {
        return isAllowed(m_preferred) ? m_preferred : QString{};
    }
    return chooseAutomatically();
}

QString PlayerSelector::chooseAutomatically() const {
    QString playing;
    qint64 playingSinceMs = 0;
    bool playingIsCurrent = false;
    QString current;
    QString first;

    for (auto entry = m_players.constBegin(); entry != m_players.constEnd(); ++entry) {
        if (!isAllowed(entry.key())) {
            continue;
        }

        const bool isCurrent = !m_systemChoice.isEmpty() && entry->application == m_systemChoice;
        if (first.isEmpty()) {
            first = entry.key();
        }
        if (isCurrent && current.isEmpty()) {
            current = entry.key();
        }
        if (entry->state != core::PlaybackState::Playing) {
            continue;
        }

        // Rule 3: the system's own before the others, and among equals the
        // one whose current stretch of playback began last. The comparison is
        // strict and the players are visited in alphabetical order, so an
        // exact tie goes to the first name.
        const bool better = playing.isEmpty() || (isCurrent && !playingIsCurrent)
                            || (isCurrent == playingIsCurrent
                                && entry->startedPlayingAtMs > playingSinceMs);
        if (better) {
            playing = entry.key();
            playingSinceMs = entry->startedPlayingAtMs;
            playingIsCurrent = isCurrent;
        }
    }

    if (!playing.isEmpty()) {
        return playing;
    }

    // Rule 4: nothing is playing. Of an application with several players, the
    // one followed until now rather than the first of them.
    if (!current.isEmpty()) {
        return applicationOf(m_selected) == m_systemChoice ? m_selected : current;
    }
    if (isAllowed(m_selected)) {
        return m_selected;
    }

    // Rule 5.
    return m_systemChoice.isEmpty() ? QString{} : first;
}

}  // namespace lw::platform
