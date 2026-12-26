#include "core/enums.h"
#include "core/fake_clock.h"
#include "core/playback_clock.h"

#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace lw::core;

class TestPlaybackClock : public QObject {
    Q_OBJECT

private slots:
    void init();

    void reportsNothingBeforeTheFirstSample();
    void takesTheFirstSampleAtFaceValue();
    void accountsForTheAgeOfASample();
    void extrapolatesWhilePlaying();
    void standsStillWhilePaused();
    void resumesFromWhereItWasPaused();
    void takesAPausedSongsPositionAsItIs();
    void takesTheFirstPositionAfterGoingOnAsItIs();
    void isRightAgainWithOneWordFromThePlayer_data();
    void isRightAgainWithOneWordFromThePlayer();
    void knowsWhereASongIsThatWentOnBeforeItWasSaid();
    void doesNotCountTheTimeASongStoodStill();
    void correctsSmallDriftGradually();
    void convergesOnRepeatedDrift();
    void treatsALargeJumpAsASeek();
    void treatsAJumpBackwardsAsASeek();
    void doesNotReportDriftAsASeek();
    void reportsEveryChange();
    void resetForgetsThePosition();
    void neverReportsANegativePosition();
    void ignoresASampleStampedInTheFuture();

private:
    std::unique_ptr<FakeClock> m_clock;
    std::unique_ptr<PlaybackClock> m_playback;
};

void TestPlaybackClock::init() {
    m_clock = std::make_unique<FakeClock>(1'000'000);
    m_playback = std::make_unique<PlaybackClock>(*m_clock);
}

void TestPlaybackClock::reportsNothingBeforeTheFirstSample() {
    QVERIFY(!m_playback->hasPosition());
    QCOMPARE(m_playback->positionMs(), 0);
    QCOMPARE(m_playback->playbackState(), PlaybackState::Stopped);
}

void TestPlaybackClock::takesTheFirstSampleAtFaceValue() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(30000, m_clock->nowMs());

    QVERIFY(m_playback->hasPosition());
    QCOMPARE(m_playback->positionMs(), 30000);
}

void TestPlaybackClock::accountsForTheAgeOfASample() {
    m_playback->setPlaybackState(PlaybackState::Playing);

    // The player reported 30 s, but that was 400 ms ago, so by now the song is
    // 400 ms further along.
    m_playback->applySample(30000, m_clock->nowMs() - 400);
    QCOMPARE(m_playback->positionMs(), 30400);
}

void TestPlaybackClock::extrapolatesWhilePlaying() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(10000, m_clock->nowMs());

    m_clock->advanceMs(2500);
    QCOMPARE(m_playback->positionMs(), 12500);

    m_clock->advanceMs(60000);
    QCOMPARE(m_playback->positionMs(), 72500);
}

void TestPlaybackClock::standsStillWhilePaused() {
    m_playback->setPlaybackState(PlaybackState::Paused);
    m_playback->applySample(10000, m_clock->nowMs());

    m_clock->advanceMs(5000);
    QCOMPARE(m_playback->positionMs(), 10000);

    m_clock->advanceMs(60000);
    QCOMPARE(m_playback->positionMs(), 10000);
}

void TestPlaybackClock::resumesFromWhereItWasPaused() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(10000, m_clock->nowMs());

    m_clock->advanceMs(2000);
    m_playback->setPlaybackState(PlaybackState::Paused);
    QCOMPARE(m_playback->positionMs(), 12000);

    // Time passing while paused must not move the song on.
    m_clock->advanceMs(30000);
    QCOMPARE(m_playback->positionMs(), 12000);

    m_playback->setPlaybackState(PlaybackState::Playing);
    m_clock->advanceMs(1000);
    QCOMPARE(m_playback->positionMs(), 13000);
}

void TestPlaybackClock::takesAPausedSongsPositionAsItIs() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(10000, m_clock->nowMs());
    m_clock->advanceMs(2000);
    m_playback->setPlaybackState(PlaybackState::Paused);

    // It stopped a little before this heard that it had.
    m_playback->applySample(11400, m_clock->nowMs());
    QCOMPARE(m_playback->positionMs(), 11400);

    // And a player that says where it goes on from before it says that it
    // does is believed too.
    m_clock->advanceMs(5000);
    m_playback->applySample(12200, m_clock->nowMs());
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_clock->advanceMs(1000);
    QCOMPARE(m_playback->positionMs(), 13200);
}

void TestPlaybackClock::takesTheFirstPositionAfterGoingOnAsItIs() {
    m_playback->setPlaybackState(PlaybackState::Paused);
    m_playback->applySample(10000, m_clock->nowMs());
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_clock->advanceMs(300);

    m_playback->applySample(11000, m_clock->nowMs());
    QCOMPARE(m_playback->positionMs(), 11000);

    // The ones after it are drift again, and taken out a little at a time.
    m_playback->applySample(11080, m_clock->nowMs());
    QCOMPARE(m_playback->positionMs(), 11020);
}

void TestPlaybackClock::isRightAgainWithOneWordFromThePlayer_data() {
    QTest::addColumn<qint64>("aheadMs");

    QTest::newRow("behind, most of a second") << qint64(900);
    QTest::newRow("behind, half a second") << qint64(500);
    QTest::newRow("a little behind") << qint64(200);
    QTest::newRow("ahead, half a second") << qint64(-500);
    QTest::newRow("ahead, most of a second") << qint64(-900);
}

// A song starts a moment after it is moved or begun, and Spotify says where it is every
// four and a half seconds. What it says then holds: worn away a part at a time, the words
// stood beside the singing for a quarter of a minute.
void TestPlaybackClock::isRightAgainWithOneWordFromThePlayer() {
    QFETCH(qint64, aheadMs);

    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(60000, m_clock->nowMs());

    m_clock->advanceMs(4500);
    m_playback->applySample(64500 + aheadMs, m_clock->nowMs());
    QCOMPARE(m_playback->positionMs(), 64500 + aheadMs);
}

// As it was told on 26 December: Spotify says that a song goes on most of a second after
// it did, where it is with it, and the two arrive in either order.
void TestPlaybackClock::knowsWhereASongIsThatWentOnBeforeItWasSaid() {
    m_playback->applySample(42163, m_clock->nowMs());

    m_clock->advanceMs(3322);
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(43054, m_clock->nowMs() - 74);
    QCOMPARE(m_playback->positionMs(), 43128);
}

// A browser says where a song is once, as it is stopped. Said again after the song has gone
// on, that is not half a minute of playing.
void TestPlaybackClock::doesNotCountTheTimeASongStoodStill() {
    const qint64 stoppedAtMs = m_clock->nowMs();
    m_playback->applySample(40000, stoppedAtMs);

    m_clock->advanceMs(30000);
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_clock->advanceMs(200);
    m_playback->applySample(40000, stoppedAtMs);
    QCOMPARE(m_playback->positionMs(), 40200);
}

void TestPlaybackClock::correctsSmallDriftGradually() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(10000, m_clock->nowMs());

    m_clock->advanceMs(1000);
    QCOMPARE(m_playback->positionMs(), 11000);

    // The player says it is 80 ms ahead of the estimate. A quarter of that is
    // taken out now, so the estimate moves but does not snap.
    m_playback->applySample(11080, m_clock->nowMs());
    QCOMPARE(m_playback->positionMs(), 11020);
}

void TestPlaybackClock::convergesOnRepeatedDrift() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(10000, m_clock->nowMs());

    // A player that is persistently 90 ms ahead is caught up with over a
    // handful of samples rather than in one jump.
    for (int sample = 0; sample < 12; ++sample) {
        m_clock->advanceMs(1000);
        const qint64 truthMs = 10000 + (sample + 1) * 1000 + 90;
        m_playback->applySample(truthMs, m_clock->nowMs());
    }

    QVERIFY(qAbs(m_playback->positionMs() - (10000 + 12000 + 90)) < 15);
}

void TestPlaybackClock::treatsALargeJumpAsASeek() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(10000, m_clock->nowMs());

    QSignalSpy seekSpy(m_playback.get(), &PlaybackClock::seeked);
    QVERIFY(seekSpy.isValid());

    m_clock->advanceMs(1000);
    m_playback->applySample(90000, m_clock->nowMs());

    QCOMPARE(seekSpy.count(), 1);
    QCOMPARE(seekSpy.at(0).at(0).toLongLong(), 90000);
    QCOMPARE(m_playback->positionMs(), 90000);
}

void TestPlaybackClock::treatsAJumpBackwardsAsASeek() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(90000, m_clock->nowMs());

    QSignalSpy seekSpy(m_playback.get(), &PlaybackClock::seeked);

    m_clock->advanceMs(1000);
    m_playback->applySample(5000, m_clock->nowMs());

    QCOMPARE(seekSpy.count(), 1);
    QCOMPARE(m_playback->positionMs(), 5000);
}

void TestPlaybackClock::doesNotReportDriftAsASeek() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(10000, m_clock->nowMs());

    QSignalSpy seekSpy(m_playback.get(), &PlaybackClock::seeked);

    m_clock->advanceMs(1000);
    m_playback->applySample(11000 + PlaybackClock::kSeekThresholdMs, m_clock->nowMs());
    QCOMPARE(seekSpy.count(), 0);

    m_clock->advanceMs(1000);
    m_playback->applySample(90000, m_clock->nowMs());
    QCOMPARE(seekSpy.count(), 1);
}

void TestPlaybackClock::reportsEveryChange() {
    QSignalSpy changeSpy(m_playback.get(), &PlaybackClock::changed);
    QVERIFY(changeSpy.isValid());

    m_playback->setPlaybackState(PlaybackState::Playing);
    QCOMPARE(changeSpy.count(), 1);

    // The same state again is not a change.
    m_playback->setPlaybackState(PlaybackState::Playing);
    QCOMPARE(changeSpy.count(), 1);

    m_playback->applySample(1000, m_clock->nowMs());
    QCOMPARE(changeSpy.count(), 2);

    m_clock->advanceMs(1000);
    m_playback->applySample(2000, m_clock->nowMs());
    QCOMPARE(changeSpy.count(), 3);

    m_playback->reset();
    QCOMPARE(changeSpy.count(), 4);
}

void TestPlaybackClock::resetForgetsThePosition() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(60000, m_clock->nowMs());
    QVERIFY(m_playback->hasPosition());

    m_playback->reset();
    QVERIFY(!m_playback->hasPosition());
    QCOMPARE(m_playback->positionMs(), 0);

    QSignalSpy seekSpy(m_playback.get(), &PlaybackClock::seeked);

    // After a reset the next sample is taken at face value, however far it is
    // from the estimate that was thrown away. This is what a resume from sleep
    // looks like.
    m_playback->applySample(5000, m_clock->nowMs());
    QCOMPARE(m_playback->positionMs(), 5000);
    QCOMPARE(seekSpy.count(), 0);
}

void TestPlaybackClock::neverReportsANegativePosition() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_playback->applySample(-5000, m_clock->nowMs());

    QCOMPARE(m_playback->positionMs(), 0);
}

void TestPlaybackClock::ignoresASampleStampedInTheFuture() {
    m_playback->setPlaybackState(PlaybackState::Playing);

    // A timestamp from the future would otherwise push the estimate backwards
    // for as long as it takes real time to catch up.
    m_playback->applySample(10000, m_clock->nowMs() + 30000);
    QCOMPARE(m_playback->positionMs(), 10000);
}

QTEST_GUILESS_MAIN(TestPlaybackClock)

#include "tst_playback_clock.moc"
