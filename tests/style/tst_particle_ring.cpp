#include "core/i_rhythm_source.h"
#include "style/particle_ring.h"

#include <QObject>
#include <QString>
#include <QTest>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

using lw::core::RhythmFrame;
using lw::style::ParticleRing;
using lw::style::RingQuality;
using lw::style::RingSettings;

namespace {

[[nodiscard]] RhythmFrame playing(qreal beat,
                                  qreal lowEnd = 0.6,
                                  qreal middle = 0.5,
                                  qreal highEnd = 0.4) {
    RhythmFrame frame;
    frame.beatStrength = beat;
    frame.bass = lowEnd;
    frame.mid = middle;
    frame.treble = highEnd;

    return frame;
}

[[nodiscard]] RhythmFrame silence() {
    return playing(0.0, 0.0, 0.0, 0.0);
}

void play(ParticleRing& ring, const RhythmFrame& frame, int forMs, bool listening = true) {
    for (int elapsed = 0; elapsed < forMs; elapsed += 16) {
        ring.advance(frame, listening, 16);
    }
}

[[nodiscard]] RingSettings someRing() {
    RingSettings settings;
    settings.beat = 1.0;
    settings.swirl = 1.0;
    return settings;
}

}  // namespace

// The ring, as a handful of numbers: what the music does to it, and what it
// does on its own.
class TestParticleRing : public QObject {
    Q_OBJECT

private slots:
    void countsOutTheThreeQualities();
    void readsAQualityBackFromItsName();
    void breathesWithNothingPlayingAtAll();
    void swellsOnABeat();
    void swellsFasterThanItSettles();
    void spreadsTheSmokeMoreSlowlyThanItSwells();
    void letsGoWhenTheMusicStops();
    void onlyEverDriftsForwards();
    void driftsFasterWhileSomethingIsPlaying();
    void refusesSettingsThatAreNotARing();
};

void TestParticleRing::countsOutTheThreeQualities() {
    QCOMPARE(lw::style::particlesIn(RingQuality::Low), 4000);
    QCOMPARE(lw::style::particlesIn(RingQuality::Medium), 12000);
    QCOMPARE(lw::style::particlesIn(RingQuality::High), 40000);
}

void TestParticleRing::readsAQualityBackFromItsName() {
    for (const RingQuality quality : {RingQuality::Low, RingQuality::Medium, RingQuality::High}) {
        QCOMPARE(lw::style::ringQualityFromName(lw::style::nameOfRingQuality(quality)), quality);
    }

    // A name nobody knows is the one a ring gets when nobody chose.
    QCOMPARE(lw::style::ringQualityFromName(QStringLiteral("enormous")), RingQuality::Medium);
}

void TestParticleRing::breathesWithNothingPlayingAtAll() {
    ParticleRing ring;
    ring.configure(someRing());

    // Nothing is playing and nothing ever was, and still it moves: a ring
    // frozen into a perfect circle reads as a picture rather than as smoke.
    qreal lowest = 1.0;
    qreal highest = 0.0;

    for (int step = 0; step < 40; ++step) {
        play(ring, silence(), 320, false);

        lowest = std::min(lowest, ring.swell());
        highest = std::max(highest, ring.swell());
    }

    QVERIFY2(highest - lowest > 0.005, qPrintable(QString::number(highest - lowest)));

    // And far too little of it to be mistaken for the music.
    QVERIFY2(highest <= ParticleRing::kBreathShare + 1e-9, qPrintable(QString::number(highest)));
    QVERIFY(lowest >= 0.0);
}

void TestParticleRing::swellsOnABeat() {
    ParticleRing ring;
    ring.configure(someRing());

    play(ring, silence(), 400, false);
    const qreal quiet = ring.swell();

    play(ring, playing(0.9), 240);

    // Well past anything the breath alone could reach.
    QVERIFY2(ring.swell() > quiet + 0.3, qPrintable(QString::number(ring.swell())));
    QVERIFY2(ring.swell() > ParticleRing::kBreathShare * 4.0,
             qPrintable(QString::number(ring.swell())));
}

void TestParticleRing::swellsFasterThanItSettles() {
    ParticleRing ring;
    ring.configure(someRing());

    // Most of the way up in one swell.
    play(ring, playing(1.0), ParticleRing::kSwellMs);
    const qreal reached = ring.swell();
    QVERIFY2(reached > 0.6, qPrintable(QString::number(reached)));

    // And the same length of time letting go leaves most of it there, which
    // is what makes the movement a breath rather than a flicker.
    play(ring, silence(), ParticleRing::kSwellMs, false);

    QVERIFY2(ring.swell() > reached / 2.0, qPrintable(QString::number(ring.swell() / reached)));
}

void TestParticleRing::spreadsTheSmokeMoreSlowlyThanItSwells() {
    ParticleRing ring;
    ring.configure(someRing());

    play(ring, playing(1.0), 120);

    // The ring answers the drum; the smoke takes the bar. At the moment the
    // beat lands, the one has moved further than the other.
    QVERIFY2(ring.swell() > ring.spread(),
             qPrintable(QString::number(ring.swell()) + QStringLiteral(" vs ") +
                        QString::number(ring.spread())));

    // And the smoke is slower to gather itself in again: given the same
    // silence, it keeps more of what it had than the ring keeps of what it
    // had. A beat therefore opens the ring out and the smoke draws itself
    // back in over the bar rather than over the beat.
    play(ring, playing(1.0), 2000);

    const qreal openedUp = ring.spread();
    const qreal swollen = ring.swell();

    play(ring, silence(), 400, false);

    const qreal smokeLeft = ring.spread() / openedUp;
    const qreal ringLeft = ring.swell() / swollen;

    QVERIFY2(smokeLeft > ringLeft * 1.3,
             qPrintable(QString::number(smokeLeft) + QStringLiteral(" vs ") +
                        QString::number(ringLeft)));
}

void TestParticleRing::letsGoWhenTheMusicStops() {
    ParticleRing ring;
    ring.configure(someRing());

    play(ring, playing(0.9), 1000);
    QVERIFY(!ring.isAtRest());

    // Nothing is listening any more, so nothing is held, however loud the
    // last frame was.
    play(ring, playing(1.0), 6000, false);

    QVERIFY2(ring.isAtRest(), qPrintable(QString::number(ring.swell())));
    QCOMPARE(ring.spread(), 0.0);
    QCOMPARE(ring.low(), 0.0);
    QCOMPARE(ring.middle(), 0.0);
    QCOMPARE(ring.high(), 0.0);

    // The breath goes on underneath it, which is all that is left.
    QVERIFY(ring.swell() <= ParticleRing::kBreathShare + 1e-9);
}

void TestParticleRing::onlyEverDriftsForwards() {
    ParticleRing ring;
    ring.configure(someRing());

    qreal last = ring.drift();

    for (int step = 0; step < 60; ++step) {
        play(ring, step % 2 == 0 ? playing(0.8) : silence(), 100, step % 3 != 0);

        // Loud or quiet, listening or not, the smoke never rewinds.
        QVERIFY2(ring.drift() >= last, qPrintable(QString::number(ring.drift())));
        last = ring.drift();
    }

    QVERIFY2(last > 0.0, qPrintable(QString::number(last)));
}

void TestParticleRing::driftsFasterWhileSomethingIsPlaying() {
    ParticleRing quiet;
    ParticleRing loud;
    quiet.configure(someRing());
    loud.configure(someRing());

    play(quiet, silence(), 3000, false);
    play(loud, playing(0.8, 0.8, 0.9, 0.7), 3000);

    QVERIFY2(loud.drift() > quiet.drift() * 1.2,
             qPrintable(QString::number(loud.drift()) + QStringLiteral(" vs ") +
                        QString::number(quiet.drift())));

    // But it travels on its own as well, so the smoke keeps moving while a
    // song holds perfectly still.
    QVERIFY2(quiet.drift() > 0.0, qPrintable(QString::number(quiet.drift())));
}

void TestParticleRing::refusesSettingsThatAreNotARing() {
    ParticleRing ring;
    ring.configure(someRing());

    RingSettings broken = someRing();
    broken.radius = 0.0;
    ring.configure(broken);

    // A ring of no size is not a ring, so the one it had is kept.
    QVERIFY(ring.settings().radius > 0.0);
}

QTEST_MAIN(TestParticleRing)
#include "tst_particle_ring.moc"
