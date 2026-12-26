#include "audio/simulated_rhythm_source.h"
#include "core/i_rhythm_source.h"

#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include <cmath>

using lw::audio::SimulatedRhythmSource;

// The beat the editor uses while nothing is playing.
//
// It is driven by a clock, so the test drives that clock rather than
// waiting: a minute of pretend music goes through in no time at all.
class TestSimulatedRhythm : public QObject {
    Q_OBJECT

private slots:
    void saysNothingUntilItIsStarted();
    void beatsAtTheTempoItWasGiven();
    void movesThroughEachBeat();
    void fallsAwayBetweenBeats();
    void offersAsManyBandsAsAsked();
    void keepsTheTempoWithinReason();
    void goesBackToNothingWhenStopped();
    void keepsWhatItSaidWhileItIsHeld();
};

void TestSimulatedRhythm::saysNothingUntilItIsStarted() {
    const SimulatedRhythmSource source;

    QVERIFY(!source.isActive());
    QCOMPARE(source.beatStrength(), 0.0);
    QCOMPARE(source.tempoBpm(), 0.0);
}

void TestSimulatedRhythm::beatsAtTheTempoItWasGiven() {
    SimulatedRhythmSource source;
    source.setBpm(120.0);
    source.setRunning(true);

    QSignalSpy spy(&source, &lw::core::IRhythmSource::beat);
    QVERIFY(spy.isValid());

    // Four seconds at two beats a second.
    for (int tick = 0; tick < 250; ++tick) {
        source.advance(16);
    }

    QVERIFY2(spy.count() >= 7 && spy.count() <= 9, qPrintable(QString::number(spy.count())));
    QCOMPARE(source.tempoBpm(), 120.0);
    QVERIFY(source.isActive());
}

void TestSimulatedRhythm::movesThroughEachBeat() {
    SimulatedRhythmSource source;
    source.setBpm(120.0);
    source.setRunning(true);

    // A beat lasts half a second at this tempo.
    source.advance(250);
    const qreal halfway = source.tempoPhase();

    source.advance(125);
    const qreal threeQuarters = source.tempoPhase();

    source.advance(125);
    const qreal roundAgain = source.tempoPhase();

    QVERIFY2(std::abs(halfway - 0.5) < 0.05, qPrintable(QString::number(halfway)));
    QVERIFY2(std::abs(threeQuarters - 0.75) < 0.05, qPrintable(QString::number(threeQuarters)));
    QVERIFY2(roundAgain < 0.05, qPrintable(QString::number(roundAgain)));
}

void TestSimulatedRhythm::fallsAwayBetweenBeats() {
    SimulatedRhythmSource source;
    source.setBpm(120.0);
    source.setRunning(true);

    source.advance(16);
    const qreal onTheBeat = source.beatStrength();

    source.advance(240);
    const qreal between = source.beatStrength();

    QVERIFY2(onTheBeat > 0.5, qPrintable(QString::number(onTheBeat)));
    QVERIFY2(between < onTheBeat * 0.6, qPrintable(QString::number(between)));
}

void TestSimulatedRhythm::offersAsManyBandsAsAsked() {
    SimulatedRhythmSource source;
    source.setBinCount(64);
    source.setRunning(true);
    source.advance(16);

    QCOMPARE(source.bins().size(), 64);

    for (const qreal level : source.bins()) {
        QVERIFY(level >= 0.0);
        QVERIFY(level <= 1.0);
    }
}

void TestSimulatedRhythm::keepsTheTempoWithinReason() {
    SimulatedRhythmSource source;

    source.setBpm(5.0);
    QVERIFY(source.bpm() >= 40.0);

    source.setBpm(1000.0);
    QVERIFY(source.bpm() <= 220.0);

    source.setBinCount(0);
    QCOMPARE(source.binCount(), 1);

    source.setBinCount(1000);
    QCOMPARE(source.binCount(), 128);
}

void TestSimulatedRhythm::goesBackToNothingWhenStopped() {
    SimulatedRhythmSource source;
    source.setRunning(true);
    source.advance(500);
    QVERIFY(source.beatStrength() > 0.0);

    source.setRunning(false);

    // Whatever was bound to it settles rather than freezing mid-pulse.
    QVERIFY(!source.isActive());
    QCOMPARE(source.beatStrength(), 0.0);
    QCOMPARE(source.tempoBpm(), 0.0);
    QVERIFY(source.bins().isEmpty());
}

void TestSimulatedRhythm::keepsWhatItSaidWhileItIsHeld() {
    SimulatedRhythmSource source;
    source.setRunning(true);
    source.advance(520);
    source.hold();

    // Nobody moves it on but whoever holds it, and it has not stopped.
    const qreal beat = source.beatStrength();
    QVERIFY(beat > 0.0);
    QTest::qWait(80);
    QVERIFY(source.isActive());
    QCOMPARE(source.beatStrength(), beat);

    source.advance(100);
    QVERIFY(source.beatStrength() < beat);
}

QTEST_MAIN(TestSimulatedRhythm)

#include "tst_simulated_rhythm.moc"
