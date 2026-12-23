#include "core/enums.h"
#include "platform/player_selector.h"

#include <QObject>
#include <QSignalSpy>
#include <QStringList>
#include <QTest>

using lw::core::PlaybackState;
using lw::platform::PlayerSelector;

namespace {

// Stand-ins for the bus names real players register. The names are invented;
// what matters is that they are distinct and ordered.
const QString kFirstPlayer = QStringLiteral("org.mpris.MediaPlayer2.first");
const QString kSecondPlayer = QStringLiteral("org.mpris.MediaPlayer2.second");
const QString kThirdPlayer = QStringLiteral("org.mpris.MediaPlayer2.third");

}  // namespace

class TestPlayerSelector : public QObject {
    Q_OBJECT

private slots:
    void init();

    void selectsNothingWithoutPlayers();
    void ignoresAPausedPlayerUntilItPlays();
    void followsTheOnlyPlayingPlayer();
    void followsTheMostRecentlyStartedPlayer();
    void doesNotSwitchWhenAnOlderPlayerIsStillPlaying();
    void keepsTheSelectionWhilePaused();
    void keepsTheSelectionWhenAnotherPlayerPauses();
    void dropsTheSelectionWhenThePlayerDisappears();
    void fallsBackToAPlayingPlayerWhenTheSelectedOneDisappears();
    void preferredPlayerWinsOverAPlayingOne();
    void preferredPlayerIsFollowedEvenWhilePaused();
    void preferredPlayerThatIsNotRunningSelectsNothing();
    void clearingThePreferenceReturnsToAutomaticSelection();
    void signalsOnlyRealChanges();
    void breaksTiesReproducibly();
    void ignoresUnknownPlayersAndEmptyNames();
    void neverFollowsAnApplicationTurnedOff();
    void turnsOffEveryPlayerOfAnApplication();
    void followsTheSystemsChoiceWhileItPlays();
    void fallsBackToAnotherWhenTheSystemsChoiceIsTurnedOff();

private:
    PlayerSelector m_selector;
};

void TestPlayerSelector::init() {
    // Each test gets a selector with no history.
    m_selector.setPreferredPlayer(QString{});
    m_selector.setIgnoredApplications({});
    m_selector.setSystemChoice(QString{});
    const QStringList existing = m_selector.players();
    for (const QString& player : existing) {
        m_selector.removePlayer(player);
    }
    QVERIFY(m_selector.players().isEmpty());
    QVERIFY(m_selector.selectedPlayer().isEmpty());
}

void TestPlayerSelector::selectsNothingWithoutPlayers() {
    QVERIFY(m_selector.selectedPlayer().isEmpty());
    QVERIFY(!m_selector.hasPlayer(kFirstPlayer));
}

void TestPlayerSelector::ignoresAPausedPlayerUntilItPlays() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Paused, 1000);
    QVERIFY(m_selector.selectedPlayer().isEmpty());

    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 2000);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);
}

void TestPlayerSelector::followsTheOnlyPlayingPlayer() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kSecondPlayer);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Paused, 1000);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 1100);

    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);
}

void TestPlayerSelector::followsTheMostRecentlyStartedPlayer() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kSecondPlayer);
    m_selector.addPlayer(kThirdPlayer);

    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);

    m_selector.setPlayerState(kThirdPlayer, PlaybackState::Playing, 2000);
    QCOMPARE(m_selector.selectedPlayer(), kThirdPlayer);

    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 3000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);
}

void TestPlayerSelector::doesNotSwitchWhenAnOlderPlayerIsStillPlaying() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kSecondPlayer);

    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 5000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);

    // The other player started earlier, so it does not take over.
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);
}

void TestPlayerSelector::keepsTheSelectionWhilePaused() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);

    // This is what keeps lyrics on screen when the user hits pause.
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Paused, 2000);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);

    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Stopped, 3000);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);
}

void TestPlayerSelector::keepsTheSelectionWhenAnotherPlayerPauses() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kSecondPlayer);

    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 1000);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Paused, 2000);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Paused, 3000);

    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);
}

void TestPlayerSelector::dropsTheSelectionWhenThePlayerDisappears() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);

    m_selector.removePlayer(kFirstPlayer);
    QVERIFY(m_selector.selectedPlayer().isEmpty());
}

void TestPlayerSelector::fallsBackToAPlayingPlayerWhenTheSelectedOneDisappears() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kSecondPlayer);

    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 2000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);

    m_selector.removePlayer(kSecondPlayer);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);
}

void TestPlayerSelector::preferredPlayerWinsOverAPlayingOne() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kSecondPlayer);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 1000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);

    m_selector.setPreferredPlayer(kFirstPlayer);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);

    // Nothing the other player does takes the selection back.
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Paused, 2000);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 3000);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);
}

void TestPlayerSelector::preferredPlayerIsFollowedEvenWhilePaused() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.setPreferredPlayer(kFirstPlayer);

    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);
    QCOMPARE(m_selector.playerState(kFirstPlayer), PlaybackState::Stopped);
}

void TestPlayerSelector::preferredPlayerThatIsNotRunningSelectsNothing() {
    m_selector.addPlayer(kSecondPlayer);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 1000);

    m_selector.setPreferredPlayer(kFirstPlayer);
    QVERIFY(m_selector.selectedPlayer().isEmpty());

    // It is picked up as soon as it shows up on the bus.
    m_selector.addPlayer(kFirstPlayer);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);
}

void TestPlayerSelector::clearingThePreferenceReturnsToAutomaticSelection() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kSecondPlayer);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 1000);
    m_selector.setPreferredPlayer(kFirstPlayer);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);

    m_selector.setPreferredPlayer(QString{});
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);
}

void TestPlayerSelector::signalsOnlyRealChanges() {
    QSignalSpy spy(&m_selector, &PlayerSelector::selectedPlayerChanged);
    QVERIFY(spy.isValid());

    m_selector.addPlayer(kFirstPlayer);
    QCOMPARE(spy.count(), 0);

    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toString(), kFirstPlayer);

    // Pausing keeps the selection, so nothing is reported.
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Paused, 2000);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 3000);
    QCOMPARE(spy.count(), 1);

    m_selector.removePlayer(kFirstPlayer);
    QCOMPARE(spy.count(), 2);
    QVERIFY(spy.at(1).at(0).toString().isEmpty());
}

void TestPlayerSelector::breaksTiesReproducibly() {
    m_selector.addPlayer(kSecondPlayer);
    m_selector.addPlayer(kThirdPlayer);

    // Two players that started playing in the same millisecond: the first in
    // alphabetical order is taken, and the answer must not depend on the order
    // the states arrived in.
    m_selector.setPlayerState(kThirdPlayer, PlaybackState::Playing, 1000);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 1000);
    const QString firstAnswer = m_selector.selectedPlayer();

    m_selector.removePlayer(kSecondPlayer);
    m_selector.removePlayer(kThirdPlayer);
    m_selector.addPlayer(kSecondPlayer);
    m_selector.addPlayer(kThirdPlayer);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 1000);
    m_selector.setPlayerState(kThirdPlayer, PlaybackState::Playing, 1000);

    QCOMPARE(m_selector.selectedPlayer(), firstAnswer);
    QCOMPARE(firstAnswer, kSecondPlayer);
}

void TestPlayerSelector::ignoresUnknownPlayersAndEmptyNames() {
    m_selector.addPlayer(QString{});
    QVERIFY(m_selector.players().isEmpty());

    // Neither of these refers to a known player, so both are no-ops.
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    m_selector.removePlayer(kFirstPlayer);
    QVERIFY(m_selector.selectedPlayer().isEmpty());

    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kFirstPlayer);
    QCOMPARE(m_selector.players().size(), 1);
}

void TestPlayerSelector::neverFollowsAnApplicationTurnedOff() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kSecondPlayer);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 2000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);

    // The song is taken from the other at once, and stays there whatever the
    // one turned off does.
    m_selector.setIgnoredApplications({kSecondPlayer});
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Paused, 3000);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 4000);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);

    // Even asked for by name, or the only one there is.
    m_selector.setPreferredPlayer(kSecondPlayer);
    QVERIFY(m_selector.selectedPlayer().isEmpty());
    m_selector.setPreferredPlayer(QString{});
    m_selector.removePlayer(kFirstPlayer);
    QVERIFY(m_selector.selectedPlayer().isEmpty());

    // One turned off before it was ever open is turned off once it is.
    m_selector.setIgnoredApplications({kThirdPlayer});
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);
    m_selector.addPlayer(kThirdPlayer);
    m_selector.setPlayerState(kThirdPlayer, PlaybackState::Playing, 5000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);

    m_selector.setIgnoredApplications({});
    QCOMPARE(m_selector.selectedPlayer(), kThirdPlayer);
}

void TestPlayerSelector::turnsOffEveryPlayerOfAnApplication() {
    // A browser is another player every time it is started, and can be two.
    const QString browser = QStringLiteral("browser");
    m_selector.addPlayer(kFirstPlayer, browser);
    m_selector.addPlayer(kSecondPlayer, browser);
    m_selector.addPlayer(kThirdPlayer);
    QCOMPARE(m_selector.applicationOf(kFirstPlayer), browser);
    QCOMPARE(m_selector.applicationOf(kThirdPlayer), kThirdPlayer);

    m_selector.setPlayerState(kThirdPlayer, PlaybackState::Playing, 1000);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 2000);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 3000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);

    m_selector.setIgnoredApplications({browser});
    QCOMPARE(m_selector.selectedPlayer(), kThirdPlayer);
}

void TestPlayerSelector::followsTheSystemsChoiceWhileItPlays() {
    m_selector.addPlayer(kFirstPlayer);
    m_selector.addPlayer(kSecondPlayer);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Playing, 2000);

    m_selector.setSystemChoice(kFirstPlayer);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);

    // Paused, it gives way to the one that is heard.
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Paused, 3000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);

    // With both paused there is nothing to go by but the system.
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Paused, 4000);
    QCOMPARE(m_selector.selectedPlayer(), kFirstPlayer);
}

void TestPlayerSelector::fallsBackToAnotherWhenTheSystemsChoiceIsTurnedOff() {
    // Turned off before anything was followed, with the other one paused:
    // that one is shown, as it would be if it were the only one open.
    m_selector.setIgnoredApplications({kFirstPlayer});
    m_selector.setSystemChoice(kFirstPlayer);
    m_selector.addPlayer(kFirstPlayer);
    m_selector.setPlayerState(kFirstPlayer, PlaybackState::Playing, 1000);
    QVERIFY(m_selector.selectedPlayer().isEmpty());

    m_selector.addPlayer(kSecondPlayer);
    m_selector.setPlayerState(kSecondPlayer, PlaybackState::Paused, 2000);
    QCOMPARE(m_selector.selectedPlayer(), kSecondPlayer);
}

QTEST_GUILESS_MAIN(TestPlayerSelector)

#include "tst_player_selector.moc"
