#include "core/i_rhythm_source.h"
#include "style/concert_lights.h"

#include <QColor>
#include <QList>
#include <QObject>
#include <QString>
#include <QTest>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

using lw::core::RhythmFrame;
using lw::style::ConcertLights;
using lw::style::LightPalette;
using lw::style::LightSettings;

namespace {

constexpr int kFrameMs = 16;

// A song playing: a level in each part of the sound, a beat as strong as it
// is said to be, and what the music has been doing over seconds.
[[nodiscard]] RhythmFrame playing(qreal beat = 0.0,
                                  qreal intensity = 0.5,
                                  qreal character = 0.5,
                                  qreal buildUp = 0.0,
                                  qreal drop = 0.0) {
    RhythmFrame frame;
    frame.beatStrength = beat;
    frame.bass = 0.5;
    frame.mid = 0.4;
    frame.treble = 0.3;

    frame.music.intensity = intensity;
    frame.music.character = character;
    frame.music.buildUp = buildUp;
    frame.music.drop = drop;
    frame.music.silent = false;

    return frame;
}

void play(ConcertLights& rig, const RhythmFrame& frame, int forMs, bool listening = true) {
    for (int elapsed = 0; elapsed < forMs; elapsed += kFrameMs) {
        rig.advance(frame, listening, kFrameMs);
    }
}

// A drum: a hard beat that falls away over the next frames, the way a beat
// strength does between one beat and the next.
void beat(ConcertLights& rig, RhythmFrame frame, qreal strength, int forMs) {
    qreal now = strength;
    for (int elapsed = 0; elapsed < forMs; elapsed += kFrameMs) {
        frame.beatStrength = now;
        rig.advance(frame, true, kFrameMs);
        now *= 0.8;
    }
}

[[nodiscard]] LightSettings rigOf(int beams) {
    LightSettings settings;
    settings.beams = beams;
    return settings;
}

// How far round the colour wheel, in degrees.
[[nodiscard]] qreal hueOf(const QColor& colour) {
    return std::max<qreal>(0.0, colour.toHsv().hsvHueF()) * 360.0;
}

[[nodiscard]] bool isCool(const QColor& colour) {
    const qreal hue = hueOf(colour);
    return hue >= 190.0 && hue <= 290.0;
}

[[nodiscard]] bool isWarm(const QColor& colour) {
    const qreal hue = hueOf(colour);
    return hue >= 300.0 || hue <= 50.0;
}

}  // namespace

// A concert rig, as the numbers it hands the shader: where each head is
// aimed, how bright it burns and in what colour, and the safety rules that
// no setting reaches past.
class TestConcertLights : public QObject {
    Q_OBJECT

private slots:
    void readsAPaletteBackFromItsName();
    void hangsTheHeadsAlongTheTop();
    void hangsTheEndsOffTheSidesOfABigRig();
    void handsOverSevenNumbersAHead();

    void isAtRestWithNothingPlayingFromTheStart();
    void comesUpWhenASongStarts();
    void showsABeatInTheFrameItIsHeard();
    void easesAHeadToItsNewAimRatherThanCuttingToIt();
    void sweepsFasterAsABuildUpClimbs();
    void bringsTheHeadsInOnADropAndThenThrowsThemOpen();

    void flashesOnADrop();
    void neverFlashesOnAnOrdinaryBeat();
    void neverFlashesMoreThanThreeTimesASecond();
    void neverFlashesPastItsCeiling();
    void neverFlashesWhenFlashesAreOff();
    void letsAFlashDieAwayBeforeTheNextMayStart();

    void isCoolWhenTheMusicIsCalm();
    void isWarmWhenTheMusicIsEnergetic();
    void keepsToAPaletteSomebodyChose();
    void keepsToOneColourInMono();

    void goesDownToOneDriftingHeadWhenTheMusicStops();
    void comesToRestOnceTheMusicHasLetGo();
    void driftsTheHazeWhileItPlays();
    void putsTheSpotOutWhenItIsTurnedOff();
};

void TestConcertLights::readsAPaletteBackFromItsName() {
    for (const LightPalette palette :
         {LightPalette::Auto, LightPalette::Cool, LightPalette::Warm, LightPalette::Mono}) {
        QCOMPARE(lw::style::lightPaletteFromName(lw::style::nameOfLightPalette(palette)), palette);
    }

    // A name nobody declared is the palette that listens.
    QCOMPARE(lw::style::lightPaletteFromName(QStringLiteral("disco")), LightPalette::Auto);
}

void TestConcertLights::hangsTheHeadsAlongTheTop() {
    ConcertLights rig;
    rig.configure(rigOf(4));

    QCOMPARE(rig.beamCount(), 4);

    qreal before = -1.0;
    for (int beam = 0; beam < 4; ++beam) {
        // Just above the top edge, so what is seen is the light rather than
        // the fixture, and spread across the screen from left to right.
        QVERIFY(rig.originY(beam) < 0.0);
        QVERIFY(rig.originX(beam) > before);
        QVERIFY(rig.originX(beam) > 0.0 && rig.originX(beam) < 1.0);
        before = rig.originX(beam);
    }

    // And each leaning in towards the middle rather than straight down.
    QVERIFY(rig.aim(0) > 0.0 || rig.aim(3) < 0.0);
}

void TestConcertLights::hangsTheEndsOffTheSidesOfABigRig() {
    ConcertLights rig;
    rig.configure(rigOf(6));

    // The two at the ends hang off the edges of the screen and point in.
    QVERIFY(rig.originX(0) <= 0.0);
    QVERIFY(rig.originX(5) >= 1.0);
    QVERIFY(rig.originY(0) > 0.0);
    QVERIFY(rig.aim(0) > 0.5);
    QVERIFY(rig.aim(5) < -0.5);
}

void TestConcertLights::handsOverSevenNumbersAHead() {
    ConcertLights rig;
    rig.configure(rigOf(5));

    const QList<qreal> numbers = rig.beamList();
    QCOMPARE(numbers.size(), 5 * ConcertLights::kNumbersPerBeam);

    // Asking for more heads than there is room for is refused rather than
    // drawn past the end of the shader's list.
    rig.configure(rigOf(ConcertLights::kMostBeams + 1));
    QCOMPARE(rig.beamCount(), 5);
}

void TestConcertLights::isAtRestWithNothingPlayingFromTheStart() {
    ConcertLights rig;
    rig.configure(rigOf(4));

    QVERIFY(rig.isAtRest());

    // A rig at rest is still a dim stage: one head, low.
    int lit = 0;
    for (int beam = 0; beam < 4; ++beam) {
        if (rig.level(beam) > 0.0) {
            ++lit;
            QVERIFY(rig.level(beam) <= ConcertLights::kIdleLevel + 1e-9);
        }
    }

    QCOMPARE(lit, 1);
    QCOMPARE(rig.flash(), 0.0);
}

void TestConcertLights::comesUpWhenASongStarts() {
    ConcertLights rig;
    rig.configure(rigOf(4));

    play(rig, playing(), 1000);

    QVERIFY(!rig.isAtRest());
    QVERIFY2(rig.presence() > 0.95, qPrintable(QString::number(rig.presence())));

    for (int beam = 0; beam < 4; ++beam) {
        QVERIFY2(rig.level(beam) > 0.4, qPrintable(QString::number(rig.level(beam))));
    }
}

void TestConcertLights::showsABeatInTheFrameItIsHeard() {
    ConcertLights rig;
    rig.configure(rigOf(4));
    play(rig, playing(), 1500);

    qreal before = 0.0;
    for (int beam = 0; beam < 4; ++beam) {
        before += rig.level(beam);
    }

    // One frame, and the beat is already on screen: not a frame later, and
    // not a little of it.
    rig.advance(playing(0.95), true, kFrameMs);

    qreal after = 0.0;
    for (int beam = 0; beam < 4; ++beam) {
        after += rig.level(beam);
    }

    QVERIFY2(after > before + 0.8, qPrintable(QStringLiteral("%1 -> %2").arg(before).arg(after)));
}

void TestConcertLights::easesAHeadToItsNewAimRatherThanCuttingToIt() {
    LightSettings settings = rigOf(4);
    settings.sweepSpeed = 0.0;

    ConcertLights rig;
    rig.configure(settings);
    play(rig, playing(), 1500);

    QList<qreal> before;
    for (int beam = 0; beam < 4; ++beam) {
        before.append(rig.aim(beam));
    }

    // A hard beat throws the whole rig somewhere new.
    rig.advance(playing(0.95), true, kFrameMs);

    QList<qreal> firstFrame;
    for (int beam = 0; beam < 4; ++beam) {
        firstFrame.append(rig.aim(beam));
    }

    play(rig, playing(0.0), 600);

    qreal travelled = 0.0;
    qreal inTheFirstFrame = 0.0;
    for (int beam = 0; beam < 4; ++beam) {
        travelled += std::abs(rig.aim(beam) - before.at(beam));
        inTheFirstFrame += std::abs(firstFrame.at(beam) - before.at(beam));
    }

    // Visibly somewhere else once it has got there...
    QVERIFY2(travelled > 4 * 0.1, qPrintable(QString::number(travelled)));

    // ...and only a little of the way there in the frame the beat landed:
    // a motor, not a cut.
    QVERIFY2(inTheFirstFrame < travelled * 0.3,
             qPrintable(QStringLiteral("%1 of %2").arg(inTheFirstFrame).arg(travelled)));
}

void TestConcertLights::sweepsFasterAsABuildUpClimbs() {
    const auto swept = [](qreal buildUp) {
        ConcertLights rig;
        rig.configure(rigOf(4));
        play(rig, playing(0.0, 0.5, 0.5, buildUp), 1000);

        qreal moved = 0.0;
        qreal last = rig.aim(0);
        for (int elapsed = 0; elapsed < 4000; elapsed += kFrameMs) {
            rig.advance(playing(0.0, 0.5, 0.5, buildUp), true, kFrameMs);
            moved += std::abs(rig.aim(0) - last);
            last = rig.aim(0);
        }

        return moved;
    };

    const qreal calm = swept(0.0);
    const qreal climbing = swept(1.0);

    QVERIFY2(calm > 0.0, "the heads should sweep even with nothing happening");
    QVERIFY2(climbing > calm * 2.0, qPrintable(QStringLiteral("%1 vs %2").arg(climbing).arg(calm)));
}

void TestConcertLights::bringsTheHeadsInOnADropAndThenThrowsThemOpen() {
    ConcertLights rig;
    rig.configure(rigOf(4));
    play(rig, playing(), 1500);

    QCOMPARE(rig.gather(), 0.0);

    // The drop arrives: inside half a second every head is on its way onto
    // the one point.
    play(rig, playing(0.0, 0.9, 0.7, 0.0, 0.9), 350);
    QVERIFY2(rig.gather() > 0.7, qPrintable(QString::number(rig.gather())));

    // Then thrown open past where they were.
    qreal widest = 0.0;
    for (int elapsed = 0; elapsed < 1500; elapsed += kFrameMs) {
        rig.advance(playing(0.0, 0.9, 0.7, 0.0, 0.9), true, kFrameMs);
        widest = std::min(widest, rig.gather());
    }
    QVERIFY2(widest < -0.5, qPrintable(QString::number(widest)));

    // And back to sweeping once it has had its moment.
    play(rig, playing(0.0, 0.9, 0.7), 2500);
    QVERIFY2(std::abs(rig.gather()) < 0.02, qPrintable(QString::number(rig.gather())));
}

void TestConcertLights::flashesOnADrop() {
    ConcertLights rig;
    rig.configure(rigOf(4));
    play(rig, playing(), 1500);

    QCOMPARE(rig.flash(), 0.0);

    // The frame the drop is heard is the frame the blinder fires.
    rig.advance(playing(0.0, 0.9, 0.7, 0.0, 0.9), true, kFrameMs);

    QVERIFY(rig.flash() > 0.0);
    QCOMPARE(rig.flashesStarted(), 1);
}

void TestConcertLights::neverFlashesOnAnOrdinaryBeat() {
    ConcertLights rig;
    rig.configure(rigOf(4));

    // A minute of hard beats with no drop in it: the blinder is for drops.
    for (int bar = 0; bar < 120; ++bar) {
        beat(rig, playing(), 1.0, 500);
    }

    QCOMPARE(rig.flashesStarted(), 0);
}

void TestConcertLights::neverFlashesMoreThanThreeTimesASecond() {
    LightSettings settings = rigOf(4);
    settings.flashStrength = 1.0;

    ConcertLights rig;
    rig.configure(settings);
    play(rig, playing(), 500);

    // The worst music there could be: a drop called again and again, with a
    // hard beat on every other frame, for ten seconds.
    QList<int> startedAt;
    int seen = 0;

    for (int elapsed = 0; elapsed < 10000; elapsed += kFrameMs) {
        const int frame = elapsed / kFrameMs;
        const qreal drop = (frame / 4) % 2 == 0 ? 1.0 : 0.0;
        const qreal hit = frame % 2 == 0 ? 1.0 : 0.0;

        rig.advance(playing(hit, 1.0, 1.0, 0.0, drop), true, kFrameMs);

        while (seen < rig.flashesStarted()) {
            startedAt.append(elapsed);
            ++seen;
        }
    }

    QVERIFY2(startedAt.size() > 3, "it should have flashed at all, to have been tested");

    // In any second whatever, three at the most: the photosensitive seizure
    // guideline, which no setting and no music reaches past.
    for (int first = 0; first < startedAt.size(); ++first) {
        int inTheSecond = 0;
        for (int other = first; other < startedAt.size(); ++other) {
            if (startedAt.at(other) - startedAt.at(first) < 1000) {
                ++inTheSecond;
            }
        }

        QVERIFY2(inTheSecond <= 3,
                 qPrintable(QStringLiteral("%1 flashes in the second from %2 ms")
                                .arg(inTheSecond)
                                .arg(startedAt.at(first))));
    }
}

void TestConcertLights::neverFlashesPastItsCeiling() {
    LightSettings settings = rigOf(4);
    settings.flashStrength = 1.0;

    ConcertLights rig;
    rig.configure(settings);
    play(rig, playing(), 500);

    rig.advance(playing(1.0, 1.0, 1.0, 0.0, 1.0), true, kFrameMs);

    QVERIFY(rig.flash() > 0.0);
    QVERIFY(rig.flash() <= ConcertLights::kFlashCeiling + 1e-9);

    // And a strength past one is held at one, not taken at its word.
    settings.flashStrength = 5.0;
    rig.configure(settings);
    QVERIFY(rig.flash() <= ConcertLights::kFlashCeiling + 1e-9);
}

void TestConcertLights::neverFlashesWhenFlashesAreOff() {
    LightSettings settings = rigOf(4);
    settings.flashes = false;

    ConcertLights rig;
    rig.configure(settings);
    play(rig, playing(), 500);

    for (int drop = 0; drop < 10; ++drop) {
        play(rig, playing(1.0, 1.0, 1.0, 0.0, 1.0), 200);
        QCOMPARE(rig.flash(), 0.0);
        play(rig, playing(), 1000);
    }

    QCOMPARE(rig.flashesStarted(), 0);

    // But the heads still answer the drop: turning the flashes off takes
    // away the blinder and nothing else.
    play(rig, playing(0.0, 1.0, 1.0, 0.0, 1.0), 300);
    QVERIFY(rig.gather() > 0.5);
}

void TestConcertLights::letsAFlashDieAwayBeforeTheNextMayStart() {
    ConcertLights rig;
    rig.configure(rigOf(4));
    play(rig, playing(), 500);

    rig.advance(playing(0.0, 1.0, 1.0, 0.0, 1.0), true, kFrameMs);
    QVERIFY(rig.flash() > 0.0);

    // Gone completely before another may start, so two of them are two
    // flashes rather than one long flicker.
    play(rig, playing(0.0, 1.0, 1.0, 0.0, 1.0), ConcertLights::kFlashApartMs - kFrameMs);
    QCOMPARE(rig.flash(), 0.0);
}

void TestConcertLights::isCoolWhenTheMusicIsCalm() {
    ConcertLights rig;
    rig.configure(rigOf(4));
    play(rig, playing(0.0, 0.05, 0.05), 8000);

    for (int beam = 0; beam < 4; ++beam) {
        QVERIFY2(isCool(rig.beamColor(beam)), qPrintable(QString::number(hueOf(rig.beamColor(beam)))));
    }

    QVERIFY(isCool(rig.washColor()));
}

void TestConcertLights::isWarmWhenTheMusicIsEnergetic() {
    ConcertLights rig;
    rig.configure(rigOf(4));
    play(rig, playing(0.0, 1.0, 1.0), 10000);

    for (int beam = 0; beam < 4; ++beam) {
        QVERIFY2(isWarm(rig.beamColor(beam)), qPrintable(QString::number(hueOf(rig.beamColor(beam)))));
    }
}

void TestConcertLights::keepsToAPaletteSomebodyChose() {
    LightSettings settings = rigOf(4);
    settings.palette = LightPalette::Cool;

    ConcertLights rig;
    rig.configure(settings);
    play(rig, playing(0.0, 1.0, 1.0), 6000);

    // Energetic music, and still cool, because that is what was asked for.
    for (int beam = 0; beam < 4; ++beam) {
        QVERIFY(isCool(rig.beamColor(beam)));
    }

    settings.palette = LightPalette::Warm;
    rig.configure(settings);
    play(rig, playing(0.0, 0.0, 0.0), 6000);

    for (int beam = 0; beam < 4; ++beam) {
        QVERIFY(isWarm(rig.beamColor(beam)));
    }
}

void TestConcertLights::keepsToOneColourInMono() {
    LightSettings settings = rigOf(4);
    settings.palette = LightPalette::Mono;
    settings.monoColor = QColor(QStringLiteral("#30ff60"));

    ConcertLights rig;
    rig.configure(settings);
    play(rig, playing(0.0, 1.0, 1.0), 3000);

    const qreal wanted = hueOf(settings.monoColor);
    for (int beam = 0; beam < 4; ++beam) {
        QVERIFY(std::abs(hueOf(rig.beamColor(beam)) - wanted) < 2.0);
    }
}

void TestConcertLights::goesDownToOneDriftingHeadWhenTheMusicStops() {
    ConcertLights rig;
    rig.configure(rigOf(4));
    play(rig, playing(), 2000);

    // The song paused, with whatever is listening still listening: the
    // music says it is silent.
    RhythmFrame quiet;
    quiet.music.silent = true;

    const qreal idleBefore = rig.aim(2);
    play(rig, quiet, 5000);

    int lit = 0;
    for (int beam = 0; beam < 4; ++beam) {
        if (rig.level(beam) > 0.0) {
            ++lit;
            QVERIFY(rig.level(beam) <= ConcertLights::kIdleLevel + 1e-9);
        }
    }

    QCOMPARE(lit, 1);
    QCOMPARE(rig.flash(), 0.0);

    // And that one is still moving, slowly: a dim stage, not a frozen one.
    const qreal idleNow = rig.aim(2);
    play(rig, quiet, 1000);
    QVERIFY(std::abs(rig.aim(2) - idleNow) > 1e-4 || std::abs(idleNow - idleBefore) > 1e-4);
}

void TestConcertLights::comesToRestOnceTheMusicHasLetGo() {
    ConcertLights rig;
    rig.configure(rigOf(4));

    play(rig, playing(), 1000);
    beat(rig, playing(), 1.0, 300);
    play(rig, playing(0.0, 0.9, 0.7, 0.0, 0.9), 400);

    QVERIFY(!rig.isAtRest());

    // Nothing listening any more. Within a few seconds the rig has gone
    // down to its idle and stopped, so the scene stops being drawn.
    for (int elapsed = 0; elapsed < 8000 && !rig.isAtRest(); elapsed += kFrameMs) {
        rig.advance(RhythmFrame{}, false, kFrameMs);
    }

    QVERIFY(rig.isAtRest());
    QCOMPARE(rig.gather(), 0.0);
    QCOMPARE(rig.flash(), 0.0);
}

void TestConcertLights::driftsTheHazeWhileItPlays() {
    ConcertLights rig;
    rig.configure(rigOf(4));

    const qreal before = rig.hazeTravelled();
    play(rig, playing(), 1000);

    QVERIFY(rig.hazeTravelled() > before);
}

void TestConcertLights::putsTheSpotOutWhenItIsTurnedOff() {
    LightSettings settings = rigOf(4);

    ConcertLights rig;
    rig.configure(settings);
    play(rig, playing(), 1500);

    QVERIFY(rig.spot() > 0.5);

    settings.followSpot = false;
    rig.configure(settings);
    QCOMPARE(rig.spot(), 0.0);
}

QTEST_APPLESS_MAIN(TestConcertLights)
#include "tst_concert_lights.moc"
