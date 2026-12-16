#include "core/i_rhythm_source.h"
#include "style/wave_strings.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QTest>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

using lw::core::RhythmFrame;
using lw::style::StringMode;
using lw::style::StringSettings;
using lw::style::WaveSource;
using lw::style::WaveStrings;

namespace {

// One analyser frame, as a spectrum: the bands and what they cover, which
// is what a source made of frequencies reads.
[[nodiscard]] RhythmFrame spectrum(qreal lowEnd, qreal middle, qreal highEnd) {
    RhythmFrame frame;
    frame.bass = lowEnd;
    frame.mid = middle;
    frame.treble = highEnd;

    frame.binLowHz = 30.0;
    frame.binHighHz = 16000.0;

    // Thirty-two log-spaced bands. The three sounds are put well inside
    // their own parts of the spectrum, with gaps between them, so that a
    // source listening to one of them cannot be hearing another.
    for (int bin = 0; bin < 32; ++bin) {
        const qreal along = static_cast<qreal>(bin) / 31.0;
        const qreal hertz = frame.binLowHz * std::pow(frame.binHighHz / frame.binLowHz, along);

        if (hertz < 150.0) {
            frame.bins.append(lowEnd);
        } else if (hertz > 400.0 && hertz < 1800.0) {
            frame.bins.append(middle);
        } else if (hertz > 5000.0 && hertz < 11000.0) {
            frame.bins.append(highEnd);
        } else {
            frame.bins.append(0.0);
        }
    }

    return frame;
}

[[nodiscard]] RhythmFrame silence() {
    return spectrum(0.0, 0.0, 0.0);
}

[[nodiscard]] StringSettings threeStrings() {
    StringSettings settings;
    settings.count = 3;
    return settings;
}

// How far from straight the set gets, measured along it rather than worked
// out, because the widest point moves as the waves travel.
[[nodiscard]] qreal widestSwing(const WaveStrings& strings, int string) {
    qreal widest = 0.0;

    for (int step = 0; step <= 200; ++step) {
        const qreal along = static_cast<qreal>(step) / 200.0;
        widest = std::max(widest, std::abs(strings.displacementAt(string, along)));
    }

    return widest;
}

// Played for that long, a frame of video at a time, which is how the thing
// being tested is actually driven.
void play(WaveStrings& strings, const RhythmFrame& frame, int forMs, bool listening = true) {
    for (int elapsed = 0; elapsed < forMs; elapsed += 16) {
        strings.advance(frame, listening, 16);
    }
}

}  // namespace

class TestWaveStrings : public QObject {
    Q_OBJECT

private slots:
    void isStraightInSilence();
    void holdsBothEndsStill();
    void drawsAsManyWavesAsItWasAsked();
    void movesTheWaveWithoutChangingItsShape();
    void keepsEveryStringOnTheSameWave();
    void makesLowerStringsSmallerInFan();
    void makesLowerStringsLateInEcho();
    void makesLowerStringsFainter();
    void risesFasterThanItFalls();
    void staysWithinTheSwingItWasGiven();
    void followsTheSourceItWasGiven();
    void readsABeatAsALevel();
    void fallsStraightWhenTheMusicStops();

    void bellIsFlatInSilence();
    void bellPinsBothEnds();
    void bellPutsTheBassInTheMiddleAndTheTrebleOut();
    void bellOpensOutwards();
    void bellKeepsOneSmoothHump();
    void bellIsTheSameOnBothSides();
    void bellSettlesWhenTheMusicStops();
};

void TestWaveStrings::isStraightInSilence() {
    WaveStrings strings;
    strings.configure(threeStrings());

    play(strings, silence(), 1000);

    for (int string = 0; string < 3; ++string) {
        QCOMPARE(widestSwing(strings, string), 0.0);
        QCOMPARE(strings.energyOf(string), 0.0);
    }

    QVERIFY(strings.isAtRest());
}

void TestWaveStrings::holdsBothEndsStill() {
    WaveStrings strings;
    strings.configure(threeStrings());

    // A string is tied down at both ends whatever the wave is doing in
    // between, and stays tied down as it travels.
    for (int step = 0; step < 60; ++step) {
        play(strings, spectrum(0.2, 0.9, 0.2), 32);

        QCOMPARE(strings.displacementAt(0, 0.0), 0.0);
        QCOMPARE(strings.displacementAt(0, 1.0), 0.0);
    }
}

void TestWaveStrings::drawsAsManyWavesAsItWasAsked() {
    StringSettings settings = threeStrings();
    settings.waves = 10.0;

    WaveStrings strings;
    strings.configure(settings);
    play(strings, spectrum(0.2, 0.9, 0.2), 600);

    // Counted by how often it crosses straight, which for ten waves made
    // of two close ones is around twenty times across the width.
    int crossings = 0;
    qreal last = strings.displacementAt(0, 0.0);

    for (int step = 1; step <= 2000; ++step) {
        const qreal here = strings.displacementAt(0, static_cast<qreal>(step) / 2000.0);
        if ((last < 0.0 && here > 0.0) || (last > 0.0 && here < 0.0)) {
            ++crossings;
        }
        last = here;
    }

    QVERIFY2(crossings >= 16 && crossings <= 28, qPrintable(QString::number(crossings)));
}

void TestWaveStrings::movesTheWaveWithoutChangingItsShape() {
    WaveStrings strings;
    strings.configure(threeStrings());

    play(strings, spectrum(0.2, 0.9, 0.2), 600);
    const qreal before = strings.displacementAt(0, 0.3);
    const qreal phaseBefore = strings.phaseOne();

    play(strings, spectrum(0.2, 0.9, 0.2), 900);

    // The two waves travel, so the pattern keeps moving even while the
    // music holds perfectly still.
    QVERIFY(!qFuzzyCompare(strings.phaseOne(), phaseBefore));
    QVERIFY2(std::abs(strings.displacementAt(0, 0.3) - before) > 1e-5,
             qPrintable(QString::number(before)));
}

void TestWaveStrings::keepsEveryStringOnTheSameWave() {
    WaveStrings strings;
    strings.configure(threeStrings());

    play(strings, spectrum(0.2, 0.9, 0.2), 800);

    // Ribbon is the one that says it plainly: every string is the same
    // wave at the same moment, so they never cross each other.
    for (int step = 0; step <= 50; ++step) {
        const qreal along = static_cast<qreal>(step) / 50.0;
        const qreal top = strings.displacementAt(0, along);

        for (int string = 1; string < 3; ++string) {
            QVERIFY2(std::abs(strings.displacementAt(string, along) - top) < 1e-9,
                     qPrintable(QString::number(along)));
        }
    }
}

void TestWaveStrings::makesLowerStringsSmallerInFan() {
    StringSettings settings = threeStrings();
    settings.mode = StringMode::Fan;

    WaveStrings strings;
    strings.configure(settings);
    play(strings, spectrum(0.2, 0.9, 0.2), 800);

    const qreal top = widestSwing(strings, 0);
    const qreal middle = widestSwing(strings, 1);
    const qreal bottom = widestSwing(strings, 2);

    QVERIFY(top > 0.0);
    QVERIFY2(middle < top && middle > top * 0.5, qPrintable(QString::number(middle / top)));
    QVERIFY2(bottom < middle, qPrintable(QString::number(bottom / middle)));
}

void TestWaveStrings::makesLowerStringsLateInEcho() {
    StringSettings settings = threeStrings();
    settings.mode = StringMode::Echo;

    WaveStrings strings;
    strings.configure(settings);

    // Quiet, then suddenly not: the top string swells first and the one
    // below it a moment later.
    play(strings, silence(), 600);
    play(strings, spectrum(0.2, 0.9, 0.2), 120);

    QVERIFY2(strings.amplitudeOf(0) > strings.amplitudeOf(1),
             qPrintable(QString::number(strings.amplitudeOf(1))));
    QVERIFY2(strings.amplitudeOf(1) > strings.amplitudeOf(2),
             qPrintable(QString::number(strings.amplitudeOf(2))));

    // And once it has travelled down them they are all swelling.
    play(strings, spectrum(0.2, 0.9, 0.2), 900);
    QVERIFY(strings.amplitudeOf(2) > 0.0);
}

void TestWaveStrings::makesLowerStringsFainter() {
    WaveStrings strings;
    strings.configure(threeStrings());

    QCOMPARE(strings.fadeOf(0), 1.0);
    QVERIFY(strings.fadeOf(1) < strings.fadeOf(0));
    QVERIFY(strings.fadeOf(2) < strings.fadeOf(1));
    QVERIFY2(strings.fadeOf(2) > 0.5, qPrintable(QString::number(strings.fadeOf(2))));
}

void TestWaveStrings::risesFasterThanItFalls() {
    WaveStrings strings;
    strings.configure(threeStrings());

    // Most of the way up in one attack.
    play(strings, spectrum(0.2, 0.9, 0.2), WaveStrings::kAttackMs);

    const qreal reached = strings.amplitudeOf(0);
    QVERIFY2(reached > 0.8 * 0.9 * strings.settings().amplitude,
             qPrintable(QString::number(reached)));

    // And the same length of time spent letting go leaves most of it
    // there, which is what makes the movement a swell rather than a
    // flicker.
    play(strings, silence(), WaveStrings::kAttackMs);

    QVERIFY2(strings.amplitudeOf(0) > reached / 3.0,
             qPrintable(QString::number(strings.amplitudeOf(0) / reached)));
}

void TestWaveStrings::staysWithinTheSwingItWasGiven() {
    StringSettings settings = threeStrings();
    settings.amplitude = 0.02;

    WaveStrings strings;
    strings.configure(settings);

    // Everything at full, for a long time: the swing is what keeps the
    // strings off the words, so it is a bound rather than a hope.
    play(strings, spectrum(1.0, 1.0, 1.0), 4000);

    for (int string = 0; string < 3; ++string) {
        QVERIFY2(widestSwing(strings, string) <= settings.amplitude * 1.02,
                 qPrintable(QString::number(widestSwing(strings, string))));
    }
}

void TestWaveStrings::followsTheSourceItWasGiven() {
    StringSettings guitar = threeStrings();
    guitar.source = WaveSource::Guitar;

    StringSettings bass = threeStrings();
    bass.source = WaveSource::Bass;

    WaveStrings onGuitar;
    WaveStrings onBass;
    onGuitar.configure(guitar);
    onBass.configure(bass);

    // Nothing but the bottom of the spectrum: the one listening to the
    // middle has nothing to follow.
    play(onGuitar, spectrum(0.9, 0.0, 0.0), 800);
    play(onBass, spectrum(0.9, 0.0, 0.0), 800);

    QVERIFY2(onBass.amplitudeOf(0) > 0.0, "the bass string heard nothing");
    QCOMPARE(onGuitar.amplitudeOf(0), 0.0);

    // And the other way round.
    WaveStrings alsoGuitar;
    alsoGuitar.configure(guitar);
    play(alsoGuitar, spectrum(0.0, 0.9, 0.0), 800);

    QVERIFY(alsoGuitar.amplitudeOf(0) > 0.0);
}

void TestWaveStrings::readsABeatAsALevel() {
    StringSettings settings = threeStrings();
    settings.source = WaveSource::Beat;

    WaveStrings strings;
    strings.configure(settings);

    RhythmFrame frame = silence();
    frame.beatStrength = 0.8;

    play(strings, frame, 400);
    QVERIFY(strings.amplitudeOf(0) > 0.0);

    // A beat that has passed leaves them straight again.
    play(strings, silence(), 3000);
    QVERIFY(strings.isAtRest());
}

void TestWaveStrings::fallsStraightWhenTheMusicStops() {
    WaveStrings strings;
    strings.configure(threeStrings());

    play(strings, spectrum(0.2, 0.9, 0.2), 1000);
    QVERIFY(!strings.isAtRest());

    // Nothing is listening any more, so nothing is held, however loud the
    // last frame was.
    play(strings, spectrum(0.9, 0.9, 0.9), 4000, false);

    QVERIFY2(strings.isAtRest(), qPrintable(QString::number(strings.amplitudeOf(0))));
    for (int string = 0; string < 3; ++string) {
        QCOMPARE(widestSwing(strings, string), 0.0);
    }
}

namespace {

[[nodiscard]] StringSettings oneBell() {
    StringSettings settings;
    settings.count = 1;
    settings.mode = StringMode::Bell;
    settings.amplitude = 0.12;
    settings.waves = 18.0;
    return settings;
}

// How tall the outline is, from the middle (nought) to an end (one).
[[nodiscard]] qreal outlineAt(const WaveStrings& strings, qreal out) {
    const QList<qreal>& outline = strings.outline();
    if (outline.isEmpty()) {
        return 0.0;
    }
    const int last = static_cast<int>(outline.size()) - 1;
    return outline.at(std::clamp(qRound(out * last), 0, last));
}

}  // namespace

void TestWaveStrings::bellIsFlatInSilence() {
    WaveStrings strings;
    strings.configure(oneBell());

    play(strings, silence(), 1000);

    QCOMPARE(widestSwing(strings, 0), 0.0);
    QCOMPARE(strings.energyOf(0), 0.0);
    QVERIFY(strings.isAtRest());
}

void TestWaveStrings::bellPinsBothEnds() {
    WaveStrings strings;
    strings.configure(oneBell());

    for (int step = 0; step < 30; ++step) {
        play(strings, spectrum(0.9, 0.9, 0.9), 32);

        QCOMPARE(strings.displacementAt(0, 0.0), 0.0);
        QCOMPARE(strings.displacementAt(0, 1.0), 0.0);
    }

    QVERIFY(widestSwing(strings, 0) > 0.0);
}

void TestWaveStrings::bellPutsTheBassInTheMiddleAndTheTrebleOut() {
    // With nothing holding it to one hump, a bass line swells the middle
    // and leaves the ends, and the treble the other way round.
    StringSettings settings = oneBell();
    settings.smoothness = 0.0;
    settings.spreadMs = 0;

    WaveStrings bass;
    bass.configure(settings);
    play(bass, spectrum(0.9, 0.0, 0.0), 400);
    QVERIFY2(outlineAt(bass, 0.05) > 0.5, qPrintable(QString::number(outlineAt(bass, 0.05))));
    QVERIFY(outlineAt(bass, 0.8) < 0.05);

    WaveStrings treble;
    treble.configure(settings);
    play(treble, spectrum(0.0, 0.0, 0.9), 400);
    QVERIFY(outlineAt(treble, 0.05) < 0.05);
    QVERIFY2(outlineAt(treble, 0.85) > 0.3,
             qPrintable(QString::number(outlineAt(treble, 0.85))));
}

void TestWaveStrings::bellOpensOutwards() {
    // A sound that reaches every band at once reaches the middle first and
    // the ends a moment later.
    StringSettings settings = oneBell();
    settings.smoothness = 0.0;
    settings.spreadMs = 160;

    WaveStrings strings;
    strings.configure(settings);
    play(strings, silence(), 200);

    RhythmFrame loud = spectrum(0.9, 0.9, 0.9);
    for (int bin = 0; bin < loud.bins.size(); ++bin) {
        loud.bins[bin] = 0.9;
    }

    play(strings, loud, 48);
    QVERIFY2(outlineAt(strings, 0.05) > 2.0 * outlineAt(strings, 0.75),
             qPrintable(QStringLiteral("%1 %2")
                            .arg(outlineAt(strings, 0.05))
                            .arg(outlineAt(strings, 0.75))));

    // And then the ends catch up.
    play(strings, loud, 400);
    QVERIFY(outlineAt(strings, 0.75) > 0.5);
}

void TestWaveStrings::bellKeepsOneSmoothHump() {
    // Three separate sounds would be three humps; held smooth, the outline
    // falls from the middle outwards. A little of each band is let through
    // on top, so a hi-hat still touches the ends, but never a hump of its
    // own.
    WaveStrings strings;
    strings.configure(oneBell());

    play(strings, spectrum(0.5, 0.9, 0.9), 600);

    const QList<qreal>& outline = strings.outline();
    QVERIFY(!outline.isEmpty());
    QVERIFY(outline.first() > 0.1);
    for (int point = 1; point < outline.size(); ++point) {
        QVERIFY2(outline.at(point) <= outline.at(point - 1) + 0.03,
                 qPrintable(QString::number(point)));
    }
}

void TestWaveStrings::bellIsTheSameOnBothSides() {
    // Held still, so the wave under the outline has not drifted to one side.
    StringSettings settings = oneBell();
    settings.flow = 0.0;

    WaveStrings strings;
    strings.configure(settings);

    play(strings, spectrum(0.9, 0.6, 0.3), 500);

    // The outline is mirrored, and the wave under it is a cosine about the
    // middle, so the line is too.
    for (int step = 1; step < 50; ++step) {
        const qreal along = step / 100.0;
        QVERIFY(std::abs(strings.displacementAt(0, along) -
                         strings.displacementAt(0, 1.0 - along)) < 1e-9);
    }
}

void TestWaveStrings::bellSettlesWhenTheMusicStops() {
    WaveStrings strings;
    strings.configure(oneBell());

    play(strings, spectrum(0.9, 0.9, 0.9), 600);
    QVERIFY(!strings.isAtRest());
    QVERIFY(widestSwing(strings, 0) > 0.0);

    play(strings, spectrum(0.9, 0.9, 0.9), 5000, false);

    QVERIFY(strings.isAtRest());
    QCOMPARE(widestSwing(strings, 0), 0.0);
}

QTEST_MAIN(TestWaveStrings)
#include "tst_wave_strings.moc"
