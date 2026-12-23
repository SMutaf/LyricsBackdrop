#include "core/i_rhythm_source.h"
#include "style/drum_hits.h"
#include "style/ink_flow.h"
#include "style/reaction.h"

#include <QObject>
#include <QTest>
#include <QtGlobal>

using lw::core::RhythmFrame;
using lw::style::DrumHits;
using lw::style::InkFlow;
using lw::style::ReactionSource;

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
    void theInkBeatsToTheKickAndThrowsOnTheSnare();
    void theInkBrightensOnTheHiHat();
    void reactionsCanFollowADrum();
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

void TestDrumsEverywhere::reactionsCanFollowADrum() {
    for (const ReactionSource source :
         {ReactionSource::Kick, ReactionSource::Snare, ReactionSource::HiHat}) {
        bool known = false;
        QCOMPARE(lw::style::sourceFromName(lw::style::nameOfSource(source), &known), source);
        QVERIFY(known);
    }
}

QTEST_GUILESS_MAIN(TestDrumsEverywhere)
#include "tst_drums_everywhere.moc"
