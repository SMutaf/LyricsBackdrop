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

QTEST_GUILESS_MAIN(TestWindowsMediaSource)

#include "tst_windows_media_source.moc"
