#include "style/spinning_record.h"

#include <QObject>
#include <QString>
#include <QTest>
#include <QtGlobal>

#include <cmath>

using lw::style::SpinningRecord;
using lw::style::SpinSettings;

namespace {

// Played for that long, a frame of video at a time, which is how the thing
// being tested is actually driven.
void play(SpinningRecord& record, bool playing, int forMs) {
    for (int elapsed = 0; elapsed < forMs; elapsed += 16) {
        record.advance(playing, 16);
    }
}

[[nodiscard]] SpinSettings at(qreal turnsPerMinute) {
    SpinSettings settings;
    settings.turnsPerMinute = turnsPerMinute;
    return settings;
}

}  // namespace

class TestSpinningRecord : public QObject {
    Q_OBJECT

private slots:
    void standsStillUntilSomethingPlays();
    void takesAboutASecondToReachSpeed();
    void turnsAtTheSpeedItWasGiven();
    void slowsToAStopRatherThanStopping();
    void staysWhereItStoppedRatherThanWindingBack();
    void keepsTheAngleWithinOneTurn();
    void saysWhenThereIsNothingLeftToDraw();
};

void TestSpinningRecord::standsStillUntilSomethingPlays() {
    SpinningRecord record;
    record.configure(at(24.0));

    play(record, false, 2000);

    QCOMPARE(record.speed(), 0.0);
    QCOMPARE(record.angleDegrees(), 0.0);
    QVERIFY(record.isAtRest());
}

void TestSpinningRecord::takesAboutASecondToReachSpeed() {
    SpinningRecord record;
    record.configure(at(24.0));

    // A record that reached its speed the instant the music started would
    // read as a picture being rotated.
    record.advance(true, 16);
    QVERIFY2(record.speed() < 0.2, qPrintable(QString::number(record.speed())));

    play(record, true, SpinningRecord::kSpinUpMs / 2);
    const qreal halfway = record.speed();
    QVERIFY2(halfway > 0.2 && halfway < 0.95, qPrintable(QString::number(halfway)));

    play(record, true, SpinningRecord::kSpinUpMs);
    QVERIFY2(record.speed() > 0.95, qPrintable(QString::number(record.speed())));
}

void TestSpinningRecord::turnsAtTheSpeedItWasGiven() {
    SpinningRecord record;

    // Half a turn a second, so that a second of turning cannot be mistaken
    // for no turning at all: a full turn ends where it started.
    record.configure(at(30.0));

    // Up to speed first, so what is measured is the speed rather than the
    // winding up.
    play(record, true, 4000);

    const qreal before = record.angleDegrees();
    play(record, true, 1000);

    qreal turned = record.angleDegrees() - before;
    if (turned < 0.0) {
        turned += 360.0;
    }

    QVERIFY2(std::abs(turned - 180.0) < 8.0, qPrintable(QString::number(turned)));
}

void TestSpinningRecord::slowsToAStopRatherThanStopping() {
    SpinningRecord record;
    record.configure(at(24.0));
    play(record, true, 4000);

    record.advance(false, 16);
    QVERIFY2(record.speed() > 0.8, qPrintable(QString::number(record.speed())));

    // Still turning a moment later, and stopped a moment after that.
    play(record, false, SpinningRecord::kSpinDownMs / 3);
    QVERIFY(record.speed() > 0.0);
    QVERIFY(!record.isAtRest());

    play(record, false, SpinningRecord::kSpinDownMs * 3);
    QVERIFY2(record.isAtRest(), qPrintable(QString::number(record.speed())));
}

void TestSpinningRecord::staysWhereItStoppedRatherThanWindingBack() {
    SpinningRecord record;
    record.configure(at(24.0));

    play(record, true, 1500);
    play(record, false, 5000);

    const qreal stoppedAt = record.angleDegrees();
    QVERIFY(stoppedAt > 0.0);

    // Put back on the turntable: it starts from where it was left.
    record.advance(true, 16);
    QVERIFY(record.angleDegrees() >= stoppedAt);
}

void TestSpinningRecord::keepsTheAngleWithinOneTurn() {
    SpinningRecord record;
    record.configure(at(90.0));

    // Left running: the angle a scene is drawn at should be as exact after
    // an hour as after a minute.
    play(record, true, 30000);

    QVERIFY2(record.angleDegrees() >= -360.0 && record.angleDegrees() <= 360.0,
             qPrintable(QString::number(record.angleDegrees())));
}

void TestSpinningRecord::saysWhenThereIsNothingLeftToDraw() {
    SpinningRecord record;
    record.configure(at(24.0));

    play(record, true, 1000);
    QVERIFY(!record.isAtRest());

    record.stop();
    QVERIFY(record.isAtRest());
    QCOMPARE(record.speed(), 0.0);
}

QTEST_MAIN(TestSpinningRecord)
#include "tst_spinning_record.moc"
