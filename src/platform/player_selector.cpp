#include "platform/player_selector.h"

namespace lw::platform {

PlayerSelector::PlayerSelector(QObject* parent) : QObject(parent) {}

void PlayerSelector::addPlayer(const QString& player) {
    if (player.isEmpty() || m_players.contains(player)) {
        return;
    }

    m_players.insert(player, Entry{});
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

QString PlayerSelector::selectedPlayer() const {
    return m_selected;
}

void PlayerSelector::reselect() {
    QString chosen;
    if (!m_preferred.isEmpty()) {
        // Rule 1: the user's choice is followed exclusively.
        chosen = m_players.contains(m_preferred) ? m_preferred : QString{};
    } else {
        chosen = chooseAutomatically();
    }

    if (chosen == m_selected) {
        return;
    }

    m_selected = chosen;
    emit selectedPlayerChanged(m_selected);
}

QString PlayerSelector::chooseAutomatically() const {
    QString best;
    qint64 bestStartedAtMs = 0;

    for (auto entry = m_players.constBegin(); entry != m_players.constEnd(); ++entry) {
        if (entry->state != core::PlaybackState::Playing) {
            continue;
        }

        // Rules 2 and 3: among the players that are playing, the one whose
        // current stretch of playback began last. The comparison is strict and
        // the players are visited in alphabetical order, so an exact tie goes
        // to the first name.
        if (best.isEmpty() || entry->startedPlayingAtMs > bestStartedAtMs) {
            best = entry.key();
            bestStartedAtMs = entry->startedPlayingAtMs;
        }
    }

    if (!best.isEmpty()) {
        return best;
    }

    // Rule 4: nothing is playing, so the previous choice stays as long as that
    // player is still around. Lyrics then survive a pause.
    return m_players.contains(m_selected) ? m_selected : QString{};
}

}  // namespace lw::platform
