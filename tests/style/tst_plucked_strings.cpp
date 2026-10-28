#include "core/i_rhythm_source.h"
#include "style/plucked_strings.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QTest>
#include <QtGlobal>

#include <algorithm>
#include <cmath>
#include <numbers>

using lw::core::RhythmFrame;
using lw::style::PluckedStrings;
using lw::style::StringSettings;

namespace {

// One analyser frame. The bands are what plucks the strings, so a test says
// what the music is doing by saying how loud each band is.
[[nodiscard]] RhythmFrame sound(qreal bass, qreal mid, qreal treble) {
    RhythmFrame frame;
    frame.bass = bass;
    frame.mid = mid;
    frame.treble = treble;
    return frame;
}

[[nodiscard]] RhythmFrame silence() {
    return sound(0.0, 0.0, 0.0);
}

// How far from straight the string gets, measured along it rather than
// worked out, because the widest point moves as the harmonics drift apart.
[[nodiscard]] qreal widestSwing(const PluckedStrings& strings, int string) {
    qreal widest = 0.0;

    for (int step = 0; step <= 100; ++step) {
        const qreal along = static_cast<qreal>(step) / 100.0;
        widest = std::max(widest, std::abs(strings.displacementAt(string, along)));
    }

    return widest;
}

// A set of strings with everything at its default.
[[nodiscard]] StringSettings threeStrings() {
    StringSettings settings;
    settings.count = 3;
    return settings;
}

// Plays that frame for that long, a frame of video at a time, which is how
// the thing being tested is actually driven.
void play(PluckedStrings& strings, const RhythmFrame& frame, int forMs, bool listening = true) {
    for (int elapsed = 0; elapsed < forMs; elapsed += 16) {
        strings.advance(frame, listening, 16);
    }
}

}  // namespace

class TestPluckedStrings : public QObject {
    Q_OBJECT

private slots:
    void isStraightUntilSomethingPlucksIt();
    void holdsBothEndsStillWhileItRings();
    void vibratesWhenPluckedAndDiesAway();
    void aLoudSteadyNoteBarelyMovesIt();
    void aJumpInABandPlucksIt();
    void aSecondPluckAddsEnergyUpToALimit();
    void staysWithinTheAmplitudeItWasGiven();
    void silenceLetsEverythingDieAway();
    void differentBandsDriveDifferentStrings();
    void tunesEachStringHigherThanTheOneBelow();
    void handsOverWeightsInTheUnitsItIsDrawnIn();
    void forgetsEverythingWhenTheCountChanges();
};

void TestPluckedStrings::isStraightUntilSomethingPlucksIt() {
    PluckedStrings strings;
    strings.configure(threeStrings());

    play(strings, silence(), 500);

    for (int string = 0; string < 3; ++string) {
        QCOMPARE(widestSwing(strings, string), 0.0);
        QCOMPARE(strings.energyOf(string), 0.0);
    }
}

void TestPluckedStrings::holdsBothEndsStillWhileItRings() {
    PluckedStrings strings;
    strings.configure(threeStrings());
    strings.pluck(0, 1.0, 0.5);

    // A string is tied down at both ends, whatever it is doing in between,
    // and stays tied down as the harmonics drift apart.
    for (int step = 0; step < 40; ++step) {
        QCOMPARE(strings.displacementAt(0, 0.0), 0.0);
        QCOMPARE(strings.displacementAt(0, 1.0), 0.0);
        strings.advance(sound(0.2, 0.2, 0.2), true, 16);
    }
}

void TestPluckedStrings::vibratesWhenPluckedAndDiesAway() {
    StringSettings settings = threeStrings();
    settings.decayMs = 600;

    PluckedStrings strings;
    strings.configure(settings);
    strings.pluck(1, 1.0, 0.5);

    const qreal struck = widestSwing(strings, 1);
    QVERIFY2(struck > 0.0, "a plucked string does not move");

    // It crosses straight rather than leaning to one side: that is what a
    // standing wave does and a drifting value does not.
    bool oneWay = false;
    bool theOther = false;

    for (int step = 0; step < 60; ++step) {
        strings.advance(silence(), true, 16);

        const qreal middle = strings.displacementAt(1, 0.5);
        oneWay = oneWay || middle > 1e-6;
        theOther = theOther || middle < -1e-6;
    }

    QVERIFY2(oneWay && theOther, "the string never swings back");

    // And a second later there is almost nothing left of it.
    play(strings, silence(), 1000);
    QVERIFY2(widestSwing(strings, 1) < struck / 10.0,
             qPrintable(QString::number(widestSwing(strings, 1))));
}

void TestPluckedStrings::aLoudSteadyNoteBarelyMovesIt() {
    const StringSettings settings = threeStrings();

    PluckedStrings strings;
    strings.configure(settings);

    // The level is held at full and never jumps again, so after the first
    // instant nothing strikes anything. What is left is the shimmer, which
    // is a fraction of the swing a pluck would give it.
    play(strings, sound(1.0, 1.0, 1.0), 4000);

    PluckedStrings struck;
    struck.configure(settings);
    struck.pluck(0, 1.0, 0.5);

    QVERIFY2(widestSwing(strings, 0) < widestSwing(struck, 0) / 4.0,
             qPrintable(QString::number(widestSwing(strings, 0))));
}

void TestPluckedStrings::aJumpInABandPlucksIt() {
    PluckedStrings strings;
    strings.configure(threeStrings());

    // Quiet, then suddenly not. Nothing else about the frame changes, so
    // the jump is the only thing that could have done it.
    play(strings, sound(0.05, 0.05, 0.05), 400);
    QCOMPARE(strings.energyOf(2), 0.0);

    strings.advance(sound(0.9, 0.05, 0.05), true, 16);

    QVERIFY2(strings.energyOf(2) > 0.0, "a kick did not pluck the bass string");
    QCOMPARE(strings.energyOf(1), 0.0);
}

void TestPluckedStrings::aSecondPluckAddsEnergyUpToALimit() {
    PluckedStrings strings;
    strings.configure(threeStrings());

    strings.pluck(0, 0.4, 0.5);
    const qreal once = strings.energyOf(0);

    strings.pluck(0, 0.4, 0.5);
    const qreal twice = strings.energyOf(0);

    QVERIFY2(twice > once, "a second pluck added nothing");

    // However hard and however often, a string cannot be pushed past full.
    for (int again = 0; again < 50; ++again) {
        strings.pluck(0, 1.0, 0.5);
    }

    QVERIFY2(strings.energyOf(0) <= 1.0, qPrintable(QString::number(strings.energyOf(0))));
}

void TestPluckedStrings::staysWithinTheAmplitudeItWasGiven() {
    StringSettings settings = threeStrings();
    settings.amplitude = 0.02;

    PluckedStrings strings;
    strings.configure(settings);

    // Struck as hard as anything can strike it, on top of a full band, and
    // still inside the swing the setting allows. This is what keeps the
    // strings off the words.
    for (int again = 0; again < 20; ++again) {
        strings.pluck(0, 1.0, 0.5);
        strings.advance(sound(1.0, 1.0, 1.0), true, 16);

        QVERIFY2(widestSwing(strings, 0) <= settings.amplitude * 1.05,
                 qPrintable(QString::number(widestSwing(strings, 0))));
    }
}

void TestPluckedStrings::silenceLetsEverythingDieAway() {
    StringSettings settings = threeStrings();
    settings.decayMs = 900;

    PluckedStrings strings;
    strings.configure(settings);

    QList<qreal> struck;
    for (int string = 0; string < 3; ++string) {
        strings.pluck(string, 1.0, 0.5);
        struck.append(widestSwing(strings, string));
    }

    // Nothing is listening any more, so nothing is held: the strings are
    // not fed however loud the last frame was.
    play(strings, sound(1.0, 1.0, 1.0), 2 * settings.decayMs, false);

    // Two decay times later there is less than a fifth of the pluck left,
    // which is what the decay setting means.
    for (int string = 0; string < 3; ++string) {
        QVERIFY2(widestSwing(strings, string) < struck.at(string) / 5.0,
                 qPrintable(QString::number(widestSwing(strings, string))));
    }

    // And it does stop rather than ring on at numbers nobody can see, so
    // that whoever is drawing it can stop drawing.
    play(strings, silence(), 12000, false);

    QVERIFY2(strings.isAtRest(), "the strings never settled");

    for (int string = 0; string < 3; ++string) {
        QCOMPARE(strings.energyOf(string), 0.0);
        QCOMPARE(widestSwing(strings, string), 0.0);
    }
}

void TestPluckedStrings::differentBandsDriveDifferentStrings() {
    PluckedStrings strings;
    strings.configure(threeStrings());

    play(strings, sound(0.05, 0.05, 0.05), 400);

    // Hats and nothing else. The string that listens to the top of the
    // spectrum rings; the others are left alone.
    strings.advance(sound(0.05, 0.05, 0.9), true, 16);

    QVERIFY2(strings.energyOf(0) > 0.0, "the treble string did not ring");
    QCOMPARE(strings.energyOf(1), 0.0);
    QCOMPARE(strings.energyOf(2), 0.0);
}

void TestPluckedStrings::tunesEachStringHigherThanTheOneBelow() {
    PluckedStrings strings;
    strings.configure(threeStrings());

    for (int string = 0; string < 3; ++string) {
        strings.pluck(string, 1.0, 0.5);
    }

    // A set of strings is a set of pitches. After the same moment, the one
    // tuned highest has travelled furthest through its own cycle.
    strings.advance(silence(), true, 40);

    const QList<qreal> top = strings.phasesOf(0);
    const QList<qreal> middle = strings.phasesOf(1);
    const QList<qreal> bottom = strings.phasesOf(2);

    QVERIFY(!top.isEmpty() && !middle.isEmpty() && !bottom.isEmpty());
    QVERIFY2(top.first() > middle.first(), "the top string is not the fastest");
    QVERIFY2(middle.first() > bottom.first(), "the bottom string is not the slowest");
}

void TestPluckedStrings::handsOverWeightsInTheUnitsItIsDrawnIn() {
    StringSettings settings = threeStrings();
    settings.amplitude = 0.02;

    PluckedStrings strings;
    strings.configure(settings);
    strings.pluck(0, 1.0, 0.35);
    strings.advance(sound(0.6, 0.6, 0.6), true, 16);

    const QList<qreal> weights = strings.amplitudesOf(0);
    const QList<qreal> phases = strings.phasesOf(0);
    QCOMPARE(weights.size(), 3);
    QCOMPARE(phases.size(), 3);

    // Whoever draws the curve builds it out of these rather than asking for
    // a point at a time, so the two have to be the same string. Without
    // this, the drawn one was forty times the size of the one measured
    // here and swung across the whole screen.
    for (int step = 0; step <= 10; ++step) {
        const qreal along = static_cast<qreal>(step) / 10.0;

        qreal built = 0.0;
        for (int harmonic = 1; harmonic <= weights.size(); ++harmonic) {
            built += weights.at(harmonic - 1) * std::sin(harmonic * std::numbers::pi * along) *
                     std::cos(phases.at(harmonic - 1));
        }

        QVERIFY2(std::abs(built - strings.displacementAt(0, along)) < 1e-9,
                 qPrintable(QString::number(along)));
    }
}

void TestPluckedStrings::forgetsEverythingWhenTheCountChanges() {
    PluckedStrings strings;
    strings.configure(threeStrings());
    strings.pluck(0, 1.0, 0.5);

    StringSettings more = threeStrings();
    more.count = 6;
    strings.configure(more);

    // A different set of strings is a different set, not the old ones with
    // three more beside them.
    for (int string = 0; string < 6; ++string) {
        QCOMPARE(strings.energyOf(string), 0.0);
    }

    // And asking about one that is not there is quiet rather than a crash.
    QCOMPARE(strings.energyOf(6), 0.0);
    QCOMPARE(strings.energyOf(-1), 0.0);
    QCOMPARE(strings.displacementAt(6, 0.5), 0.0);
}

QTEST_MAIN(TestPluckedStrings)
#include "tst_plucked_strings.moc"
