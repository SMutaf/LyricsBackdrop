#include "core/monotonic_clock.h"
#include "platform/media_source_factory.h"
#include "platform/windows/windows_media_source.h"

#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace lw;

// These are lifetime and contract tests, not behaviour tests: whether a media
// session exists depends on what the machine happens to be playing, so nothing
// here asserts that events arrive. What it does prove is that subscribing,
// unsubscribing and destroying the source is safe in every order, including
// while Windows still has callbacks in flight. Those are the mistakes that
// would show up as a crash on a user's machine rather than as a failing test.
class TestWindowsMediaSource : public QObject {
    Q_OBJECT

private slots:
    void startsAndStops();
    void startIsIdempotent();
    void stopWithoutStartIsHarmless();
    void survivesDestructionWhileRunning();
    void survivesRepeatedCycles();
    void deliversNoSignalsBeforeStart();
    void factoryProducesAWorkingSource();
    void neverFollowsAPlayerTurnedOff();

private:
    core::MonotonicClock m_clock;
};

void TestWindowsMediaSource::startsAndStops() {
    platform::WindowsMediaSource source(m_clock);
    QVERIFY(!source.isRunning());

    source.start();
    QVERIFY(source.isRunning());

    source.stop();
    QVERIFY(!source.isRunning());
}

void TestWindowsMediaSource::startIsIdempotent() {
    platform::WindowsMediaSource source(m_clock);

    source.start();
    source.start();
    source.start();
    QVERIFY(source.isRunning());

    source.stop();
    QVERIFY(!source.isRunning());

    source.stop();
    QVERIFY(!source.isRunning());
}

void TestWindowsMediaSource::stopWithoutStartIsHarmless() {
    platform::WindowsMediaSource source(m_clock);
    source.stop();
    QVERIFY(!source.isRunning());
}

void TestWindowsMediaSource::survivesDestructionWhileRunning() {
    {
        platform::WindowsMediaSource source(m_clock);
        source.start();

        // Give the asynchronous session manager request a chance to be in
        // flight when the source goes away.
        QTest::qWait(150);
    }

    // Anything Windows posted for the destroyed source must be discarded
    // rather than delivered.
    QTest::qWait(150);
    QVERIFY(true);
}

void TestWindowsMediaSource::survivesRepeatedCycles() {
    platform::WindowsMediaSource source(m_clock);

    for (int i = 0; i < 5; ++i) {
        source.start();
        QTest::qWait(30);
        source.stop();
    }

    QVERIFY(!source.isRunning());
}

void TestWindowsMediaSource::deliversNoSignalsBeforeStart() {
    platform::WindowsMediaSource source(m_clock);

    QSignalSpy trackSpy(&source, &core::IMediaSource::trackChanged);
    QSignalSpy stateSpy(&source, &core::IMediaSource::playbackStateChanged);
    QSignalSpy positionSpy(&source, &core::IMediaSource::positionUpdated);

    QTest::qWait(150);

    QCOMPARE(trackSpy.count(), 0);
    QCOMPARE(stateSpy.count(), 0);
    QCOMPARE(positionSpy.count(), 0);
}

void TestWindowsMediaSource::factoryProducesAWorkingSource() {
    const std::unique_ptr<core::IMediaSource> source = platform::createMediaSource(m_clock);
    QVERIFY(source != nullptr);

    source->start();
    QTest::qWait(50);
    source->stop();
}

void TestWindowsMediaSource::neverFollowsAPlayerTurnedOff() {
    platform::WindowsMediaSource source(m_clock);
    QVERIFY(source.players().isEmpty());
    QVERIFY(source.followedPlayer().isEmpty());

    // Whatever is open here, one of them or none is followed, and it is one
    // of those listed, by a name somebody can read.
    source.start();
    QTest::qWait(700);
    QStringList ids;
    for (const core::MediaPlayer& player : source.players()) {
        QVERIFY(!player.id.isEmpty());
        QVERIFY(!player.name.isEmpty());
        QVERIFY2(!ids.contains(player.id), qPrintable(player.id));
        ids.append(player.id);
    }
    QVERIFY(source.followedPlayer().isEmpty() || ids.contains(source.followedPlayer()));

    // Turned off one after another, it is always one of the others.
    QStringList off;
    while (!source.followedPlayer().isEmpty()) {
        off.append(source.followedPlayer());
        QSignalSpy spy(&source, &core::IMediaSource::playersChanged);
        source.setIgnoredPlayers(off);
        QCOMPARE(spy.count(), 1);
        QVERIFY(!off.contains(source.followedPlayer()));
    }

    // And with nothing left to follow, nothing plays.
    QSignalSpy stateSpy(&source, &core::IMediaSource::playbackStateChanged);
    source.setIgnoredPlayers({});
    source.setIgnoredPlayers(ids);
    QVERIFY(source.followedPlayer().isEmpty());
    if (!stateSpy.isEmpty()) {
        QCOMPARE(stateSpy.last().at(0).value<core::PlaybackState>(), core::PlaybackState::Stopped);
    }

    source.stop();
    QVERIFY(source.players().isEmpty());
}

QTEST_GUILESS_MAIN(TestWindowsMediaSource)

#include "tst_windows_media_source.moc"
