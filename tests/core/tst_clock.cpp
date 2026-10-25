#include "core/fake_clock.h"
#include "core/i_clock.h"
#include "core/monotonic_clock.h"

#include <QObject>
#include <QTest>
#include <QThread>

#include <memory>

using namespace lw::core;

class TestClock : public QObject {
    Q_OBJECT

private slots:
    void monotonicClockNeverGoesBackwards();
    void monotonicClockAdvancesWithRealTime();
    void monotonicClockInstancesShareAnOrigin();

    void fakeClockStartsAtGivenTime();
    void fakeClockOnlyMovesWhenAsked();
    void fakeClockAdvancesAndJumps();

    void clocksAreUsableThroughTheInterface();
};

void TestClock::monotonicClockNeverGoesBackwards() {
    const MonotonicClock clock;

    qint64 previous = clock.nowMs();
    for (int i = 0; i < 1000; ++i) {
        const qint64 current = clock.nowMs();
        QVERIFY(current >= previous);
        previous = current;
    }
}

void TestClock::monotonicClockAdvancesWithRealTime() {
    const MonotonicClock clock;

    const qint64 before = clock.nowMs();
    QThread::msleep(20);
    const qint64 after = clock.nowMs();

    // Generous bounds: this only has to prove the unit is milliseconds and
    // that time moves forward, not that sleeping is precise.
    QVERIFY(after - before >= 10);
    QVERIFY(after - before < 5000);
}

void TestClock::monotonicClockInstancesShareAnOrigin() {
    const MonotonicClock first;
    const MonotonicClock second;

    const qint64 fromFirst = first.nowMs();
    const qint64 fromSecond = second.nowMs();

    QVERIFY(qAbs(fromSecond - fromFirst) < 1000);
}

void TestClock::fakeClockStartsAtGivenTime() {
    QCOMPARE(FakeClock{}.nowMs(), 0);
    QCOMPARE(FakeClock{5000}.nowMs(), 5000);
}

void TestClock::fakeClockOnlyMovesWhenAsked() {
    const FakeClock clock{1234};

    QCOMPARE(clock.nowMs(), 1234);
    QThread::msleep(20);
    QCOMPARE(clock.nowMs(), 1234);
}

void TestClock::fakeClockAdvancesAndJumps() {
    FakeClock clock;

    clock.advanceMs(250);
    QCOMPARE(clock.nowMs(), 250);

    clock.advanceMs(0);
    QCOMPARE(clock.nowMs(), 250);

    clock.advanceMs(750);
    QCOMPARE(clock.nowMs(), 1000);

    clock.setNowMs(60000);
    QCOMPARE(clock.nowMs(), 60000);
}

void TestClock::clocksAreUsableThroughTheInterface() {
    const std::unique_ptr<IClock> real = std::make_unique<MonotonicClock>();
    QVERIFY(real->nowMs() >= 0);

    auto fake = std::make_unique<FakeClock>(42);
    const IClock& asInterface = *fake;
    QCOMPARE(asInterface.nowMs(), 42);

    fake->advanceMs(8);
    QCOMPARE(asInterface.nowMs(), 50);
}

QTEST_GUILESS_MAIN(TestClock)

#include "tst_clock.moc"
