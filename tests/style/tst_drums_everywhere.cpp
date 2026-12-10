#include "core/i_rhythm_source.h"
#include "style/concert_lights.h"
#include "style/drum_hits.h"
#include "style/ink_flow.h"
#include "style/particle_ring.h"
#include "style/reaction.h"
#include "style/wave_strings.h"

#include <QObject>
#include <QTest>
#include <QtGlobal>

#include <algorithm>

using lw::core::RhythmFrame;
using lw::style::ConcertLights;
using lw::style::DrumHits;
using lw::style::InkFlow;
using lw::style::ParticleRing;
using lw::style::ReactionSource;
using lw::style::WaveSource;

namespace {

constexpr int kFrameMs = 16;

// A song playing with nothing much in it: no beat, no bass, so that what a
// drum does is all there is to see.
[[nodiscard]] RhythmFrame quiet() {
    RhythmFrame frame;
    frame.mid = 0.2;
    frame.music.intensity = 0.5;
    frame.music.character = 0.5;
    frame.music.silent = false;
    return frame;
}

[[nodiscard]] RhythmFrame withKick(qreal level = 0.9) {
    RhythmFrame frame = quiet();
    frame.kick = level;
    return frame;
}

[[nodiscard]] RhythmFrame withSnare(qreal level = 0.9) {
    RhythmFrame frame = quiet();
    frame.snare = level;
    return frame;
}

[[nodiscard]] RhythmFrame withHat(qreal level = 0.9) {
    RhythmFrame frame = quiet();
    frame.hat = level;
    return frame;
}

template <typename Effect>
void play(Effect& effect, const RhythmFrame& frame, int ms) {
    for (int t = 0; t < ms; t += kFrameMs) {
        effect.advance(frame, true, kFrameMs);
    }
}

}  // namespace

// Every effect hears the kick, the snare and the hi-hat apart, each doing
// its own thing with them, so that the eye can follow the drum pattern
// rather than only the beat.
class TestDrumsEverywhere : public QObject {
    Q_OBJECT

private slots:
    void aHitIsTheJumpNotTheLevel();
    void forgetsTheDrumsWhenTheyStop();
    void theRingSwellsOnTheKickAndSpreadsOnTheSnare();
    void theInkBeatsToTheKickAndThrowsOnTheSnare();
    void theInkBrightensOnTheHiHat();
    void theLightsAnswerEachDrum();
    void stringsAndReactionsCanFollowADrum();
};

void TestDrumsEverywhere::aHitIsTheJumpNotTheLevel() {
    DrumHits drums;
    drums.hear(withKick(0.9), true, 0.016);
    QVERIFY(drums.kickLanded);
    QVERIFY(drums.apart);

    // Held, or decaying, is not a new hit.
    drums.hear(withKick(0.9), true, 0.016);
    QVERIFY(!drums.kickLanded);
    drums.hear(withKick(0.6), true, 0.016);
    QVERIFY(!drums.kickLanded);

    // Not listening is hearing nothing.
    drums.hear(withSnare(0.9), false, 0.016);
    QVERIFY(!drums.snareLanded);
    QCOMPARE(drums.snare, 0.0);
}

void TestDrumsEverywhere::forgetsTheDrumsWhenTheyStop() {
    DrumHits drums;
    drums.hear(withHat(), true, 0.016);
    QVERIFY(drums.apart);

    // A source that does not tell them apart says nothing about them, and
    // after a while the effects go back to the beat alone.
    for (int t = 0; t < 2500; t += kFrameMs) {
        drums.hear(quiet(), true, kFrameMs / 1000.0);
    }
    QVERIFY(!drums.apart);
}

void TestDrumsEverywhere::theRingSwellsOnTheKickAndSpreadsOnTheSnare() {
    {
        ParticleRing ring;
        play(ring, quiet(), 500);
        const qreal before = ring.swell();

        // On the ring in the very frame it is heard.
        ring.advance(withKick(), true, kFrameMs);
        QVERIFY(ring.swell() > before + 0.2);
    }

    {
        ParticleRing ring;
        play(ring, quiet(), 500);
        const qreal swellBefore = ring.swell();
        const qreal spreadBefore = ring.spread();

        play(ring, withSnare(), 300);

        // The snare spreads the smoke without pushing the ring out.
        QVERIFY(ring.spread() > spreadBefore + 0.1);
        QVERIFY(ring.swell() < swellBefore + 0.05);
    }

    {
        ParticleRing ring;
        play(ring, quiet(), 500);
        ring.advance(withHat(), true, kFrameMs);
        QVERIFY(ring.high() > 0.5);
    }
}

void TestDrumsEverywhere::theInkBeatsToTheKickAndThrowsOnTheSnare() {
    InkFlow kicked;
    play(kicked, quiet(), 500);
    kicked.advance(withKick(), true, kFrameMs);

    InkFlow snared;
    play(snared, quiet(), 500);
    snared.advance(withSnare(), true, kFrameMs);

    QVERIFY2(kicked.pulse() > snared.pulse() + 0.2, "the core should beat to the kick");
    QVERIFY2(snared.burst() > kicked.burst(), "the snare should throw harder than the kick");
}

void TestDrumsEverywhere::theInkBrightensOnTheHiHat() {
    InkFlow ink;
    play(ink, quiet(), 500);
    const qreal before = ink.brightness();

    ink.advance(withHat(), true, kFrameMs);
    QVERIFY(ink.brightness() > before + 0.2);

    // And it is gone again within a fraction of a second.
    play(ink, quiet(), 600);
    QVERIFY(ink.brightness() < before + 0.05);
}

void TestDrumsEverywhere::theLightsAnswerEachDrum() {
    const auto brightest = [](const ConcertLights& lights) {
        qreal most = 0.0;
        for (int beam = 0; beam < lights.settings().beams; ++beam) {
            most = std::max(most, lights.level(beam));
        }
        return most;
    };

    // The kick throws the heads, which light up as they go.
    {
        ConcertLights lights;
        play(lights, quiet(), 1500);
        const qreal before = brightest(lights);
        lights.advance(withKick(), true, kFrameMs);
        QVERIFY(brightest(lights) > before + 0.2);
    }

    // The snare punches the wash from below.
    {
        ConcertLights lights;
        play(lights, quiet(), 1500);
        const qreal before = lights.wash();
        lights.advance(withSnare(), true, kFrameMs);
        QVERIFY(lights.wash() > before + 0.2);
    }

    // The hi-hat is a shimmer on every head, a small one.
    {
        ConcertLights lights;
        play(lights, quiet(), 1500);
        const qreal before = lights.level(0);
        lights.advance(withHat(), true, kFrameMs);
        QVERIFY(lights.level(0) > before + 0.05);
        QVERIFY(lights.level(0) < before + 0.3);
    }
}

void TestDrumsEverywhere::stringsAndReactionsCanFollowADrum() {
    QCOMPARE(lw::style::levelOf(withKick(0.7), WaveSource::Kick), 0.7);
    QCOMPARE(lw::style::levelOf(withSnare(0.6), WaveSource::Snare), 0.6);
    QCOMPARE(lw::style::levelOf(withHat(0.5), WaveSource::HiHat), 0.5);
    QCOMPARE(lw::style::levelOf(withKick(0.7), WaveSource::Snare), 0.0);

    for (const WaveSource source : {WaveSource::Kick, WaveSource::Snare, WaveSource::HiHat}) {
        QCOMPARE(lw::style::waveSourceFromName(lw::style::nameOfWaveSource(source)), source);
    }

    for (const ReactionSource source :
         {ReactionSource::Kick, ReactionSource::Snare, ReactionSource::HiHat}) {
        bool known = false;
        QCOMPARE(lw::style::sourceFromName(lw::style::nameOfSource(source), &known), source);
        QVERIFY(known);
    }
}

QTEST_GUILESS_MAIN(TestDrumsEverywhere)
#include "tst_drums_everywhere.moc"
