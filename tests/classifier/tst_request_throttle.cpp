#include "classifier/request_throttle.h"

#include <QObject>
#include <QTest>

using lw::classifier::RequestThrottle;

class TestRequestThrottle : public QObject {
    Q_OBJECT

private slots:
    void letsTheFirstRequestThroughAtOnce();
    void spacesOutABurst();
    void doesNotDelayRequestsThatAreAlreadyApart();
    void countsFromTheSlotHandedOutNotFromNow();
    void peekDoesNotClaimASlot();
    void resetGivesUpEveryReservation();
    void anIntervalOfZeroNeverWaits();
    void rejectsANegativeInterval();
};

void TestRequestThrottle::letsTheFirstRequestThroughAtOnce() {
    RequestThrottle throttle(1000);

    QCOMPARE(throttle.minimumIntervalMs(), 1000);
    QCOMPARE(throttle.peekMs(5000), 0);
    QCOMPARE(throttle.reserveMs(5000), 0);
}

void TestRequestThrottle::spacesOutABurst() {
    RequestThrottle throttle(1000);

    // Five lookups asked for in the same instant, as happens when a user
    // skips through a playlist. They are slowed down, never refused.
    QCOMPARE(throttle.reserveMs(5000), 0);
    QCOMPARE(throttle.reserveMs(5000), 1000);
    QCOMPARE(throttle.reserveMs(5000), 2000);
    QCOMPARE(throttle.reserveMs(5000), 3000);
    QCOMPARE(throttle.reserveMs(5000), 4000);
}

void TestRequestThrottle::doesNotDelayRequestsThatAreAlreadyApart() {
    RequestThrottle throttle(1000);

    QCOMPARE(throttle.reserveMs(5000), 0);
    QCOMPARE(throttle.reserveMs(6000), 0);
    QCOMPARE(throttle.reserveMs(30000), 0);
}

void TestRequestThrottle::countsFromTheSlotHandedOutNotFromNow() {
    RequestThrottle throttle(1000);

    QCOMPARE(throttle.reserveMs(5000), 0);

    // Half a second later a second request still has to wait out the rest of
    // the interval, not a whole new one.
    QCOMPARE(throttle.reserveMs(5500), 500);

    // And the third waits behind the second.
    QCOMPARE(throttle.reserveMs(5500), 1500);
}

void TestRequestThrottle::peekDoesNotClaimASlot() {
    RequestThrottle throttle(1000);

    QCOMPARE(throttle.reserveMs(5000), 0);
    QCOMPARE(throttle.peekMs(5000), 1000);
    QCOMPARE(throttle.peekMs(5000), 1000);
    QCOMPARE(throttle.reserveMs(5000), 1000);
}

void TestRequestThrottle::resetGivesUpEveryReservation() {
    RequestThrottle throttle(1000);

    QCOMPARE(throttle.reserveMs(5000), 0);
    QCOMPARE(throttle.reserveMs(5000), 1000);

    throttle.reset();
    QCOMPARE(throttle.peekMs(5000), 0);
    QCOMPARE(throttle.reserveMs(5000), 0);
}

void TestRequestThrottle::anIntervalOfZeroNeverWaits() {
    RequestThrottle throttle(0);

    QCOMPARE(throttle.reserveMs(5000), 0);
    QCOMPARE(throttle.reserveMs(5000), 0);
    QCOMPARE(throttle.reserveMs(5000), 0);
}

void TestRequestThrottle::rejectsANegativeInterval() {
    const RequestThrottle throttle(-1000);
    QCOMPARE(throttle.minimumIntervalMs(), 0);
}

QTEST_GUILESS_MAIN(TestRequestThrottle)

#include "tst_request_throttle.moc"
