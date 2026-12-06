#include "core/i_rhythm_source.h"
#include "style/ink_flow.h"

#include <QObject>
#include <QPointF>
#include <QString>
#include <QTest>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

using lw::core::RhythmFrame;
using lw::style::InkFlow;
using lw::style::InkPaper;
using lw::style::InkQuality;
using lw::style::InkSettings;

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

void play(InkFlow& flow, const RhythmFrame& frame, int forMs, bool listening = true) {
    for (int elapsed = 0; elapsed < forMs; elapsed += 16) {
        flow.advance(frame, listening, 16);
    }
}

[[nodiscard]] InkSettings someInk() {
    InkSettings settings;
    settings.burst = 1.0;
    settings.turbulence = 1.0;
    settings.coreDrift = 1.0;
    return settings;
}

}  // namespace

// What the music does to a drop of ink. None of this is a filament: the
// filaments are moved by the graphics card, and these are the numbers that
// movement is given.
class TestInkFlow : public QObject {
    Q_OBJECT

private slots:
    void countsOutTheThreeQualities();
    void readsAQualityBackFromItsName();
    void readsThePaperBackFromItsName();
    void readsTheShapeBackFromItsName();
    void throwsTheInkOnABeat();
    void landsAThrowAtOnceAndDispersesItSlowly();
    void litsTheStrandsWithTheTopOfTheSound();
    void keepsFlowingWhileTheMusicIsQuiet();
    void runsFasterWithTheBottomOfTheSound();
    void curlsWithTheMiddleAndFinesWithTheTop();
    void onlyEverTravelsForwards();
    void holdsTheCoreStillUnlessAskedToWanderIt();
    void putsTheCoreWhereItWasPutAndSqueezesItThere();
    void wandersTheCoreWithoutLeavingThePaper();
    void runsSlowAndHeldThroughSustainedSoundAndOnThroughStruck();
    void throwsTheInkFarHarderOnADropThanOnABeat();
    void lightsAFewSecondaryBurstsOnADropAndNotOnEveryOne();
    void turnsTheSecondaryBurstsOffWhenAskedTo();
    void gathersItselfInWhenTheMusicStops();
    void goesOnBreathingWhileItIsGathered();
    void burstsApartAgainWhenSomethingPlays();
    void settlesWhenTheMusicStops();
    void refusesSettingsThatAreNotInk();
};

void TestInkFlow::countsOutTheThreeQualities() {
    // Powers of four, because the filaments live in a square of texels and
    // a square that is not full is filaments nobody asked for.
    QCOMPARE(lw::style::particlesIn(InkQuality::Low), 256);
    QCOMPARE(lw::style::particlesIn(InkQuality::Medium), 1024);
    QCOMPARE(lw::style::particlesIn(InkQuality::High), 4096);
}

void TestInkFlow::readsAQualityBackFromItsName() {
    for (const InkQuality quality : {InkQuality::Low, InkQuality::Medium, InkQuality::High}) {
        QCOMPARE(lw::style::inkQualityFromName(lw::style::nameOfInkQuality(quality)), quality);
    }

    QCOMPARE(lw::style::inkQualityFromName(QStringLiteral("enormous")), InkQuality::Medium);
}

void TestInkFlow::readsThePaperBackFromItsName() {
    for (const InkPaper paper : {InkPaper::Light, InkPaper::Dark}) {
        QCOMPARE(lw::style::inkPaperFromName(lw::style::nameOfInkPaper(paper)), paper);
    }

    QCOMPARE(lw::style::inkPaperFromName(QStringLiteral("parchment")), InkPaper::Light);
}

void TestInkFlow::readsTheShapeBackFromItsName() {
    for (const lw::style::InkShape shape : {lw::style::InkShape::Dot, lw::style::InkShape::Heart}) {
        QCOMPARE(lw::style::inkShapeFromName(lw::style::nameOfInkShape(shape)), shape);
    }

    // A name this does not know is a dot, the plainer of the two.
    QCOMPARE(lw::style::inkShapeFromName(QStringLiteral("star")), lw::style::InkShape::Dot);
}

void TestInkFlow::throwsTheInkOnABeat() {
    InkFlow flow;
    flow.configure(someInk());

    play(flow, silence(), 400, false);
    QCOMPARE(flow.burst(), 0.0);

    play(flow, playing(0.9), 160);

    QVERIFY2(flow.burst() > 0.4, qPrintable(QString::number(flow.burst())));
}

void TestInkFlow::landsAThrowAtOnceAndDispersesItSlowly() {
    InkFlow flow;
    flow.configure(someInk());

    play(flow, silence(), 300, false);
    QCOMPARE(flow.burst(), 0.0);

    // One frame. A beat smoothed on the way up is a beat that arrives
    // late, and late is the thing the eye notices, so the throw is taken
    // whole on the frame it was heard.
    flow.advance(playing(1.0), true, 16);

    QVERIFY2(flow.burst() > 0.9, qPrintable(QString::number(flow.burst())));
    QVERIFY2(flow.pulse() > 0.9, qPrintable(QString::number(flow.pulse())));

    const qreal landed = flow.burst();

    // And the way back down is a curve: a quarter of a second of silence
    // leaves most of the throw there.
    play(flow, silence(), 250, false);

    QVERIFY2(flow.burst() > landed * 0.3, qPrintable(QString::number(flow.burst() / landed)));

    // The core lets go faster than the ink does, because the core is what
    // the eye is on.
    QVERIFY2(flow.pulse() < flow.burst(),
             qPrintable(QString::number(flow.pulse()) + QStringLiteral(" vs ") +
                        QString::number(flow.burst())));
}

void TestInkFlow::litsTheStrandsWithTheTopOfTheSound() {
    InkFlow flow;
    flow.configure(someInk());

    // A bright passage is a brighter drawing rather than a bigger one, so
    // the top of the sound lifts how brightly a strand is drawn and
    // nothing else. There is always some: ink that went out altogether in
    // a quiet passage would be a scene that blinks.
    play(flow, silence(), 300, false);
    const qreal quiet = flow.brightness();

    QVERIFY2(quiet > 0.0, qPrintable(QString::number(quiet)));

    play(flow, playing(0.0, 0.2, 0.2, 1.0), 200);

    QVERIFY2(flow.brightness() > quiet,
             qPrintable(QString::number(flow.brightness()) + QStringLiteral(" vs ") +
                        QString::number(quiet)));
    QVERIFY2(flow.brightness() <= 1.0, qPrintable(QString::number(flow.brightness())));
}

void TestInkFlow::keepsFlowingWhileTheMusicIsQuiet() {
    InkFlow flow;
    flow.configure(someInk());

    // A song playing almost nothing at all. The strands thin out and drift
    // slowly; what they never do is stop.
    play(flow, playing(0.0, 0.02, 0.02, 0.02), 1500);

    // The floor is a share of the speed the flow was set to run at, so
    // that is what it is measured against.
    const qreal floor = InkFlow::kSlowestFlow * flow.settings().flowSpeed;

    QVERIFY2(flow.flow() >= floor, qPrintable(QString::number(flow.flow())));
    QVERIFY2(flow.flow() < floor * 1.6, qPrintable(QString::number(flow.flow())));
}

void TestInkFlow::runsFasterWithTheBottomOfTheSound() {
    InkFlow quiet;
    InkFlow loud;
    quiet.configure(someInk());
    loud.configure(someInk());

    play(quiet, playing(0.0, 0.05, 0.5, 0.5), 1200);
    play(loud, playing(0.0, 0.95, 0.5, 0.5), 1200);

    QVERIFY2(loud.flow() > quiet.flow() * 1.8,
             qPrintable(QString::number(loud.flow()) + QStringLiteral(" vs ") +
                        QString::number(quiet.flow())));
}

void TestInkFlow::curlsWithTheMiddleAndFinesWithTheTop() {
    InkFlow flow;
    flow.configure(someInk());

    play(flow, playing(0.0, 0.2, 0.9, 0.1), 1200);
    const qreal curledHard = flow.turbulence();
    const qreal fineLittle = flow.detail();

    InkFlow other;
    other.configure(someInk());
    play(other, playing(0.0, 0.2, 0.1, 0.9), 1200);

    // The middle of the sound is what curls it; the top is what puts the
    // fine detail on. They are different questions with different answers.
    QVERIFY2(curledHard > other.turbulence(), qPrintable(QString::number(curledHard)));
    QVERIFY2(other.detail() > fineLittle, qPrintable(QString::number(other.detail())));
}

void TestInkFlow::onlyEverTravelsForwards() {
    InkFlow flow;
    flow.configure(someInk());

    qreal last = flow.travelled();

    for (int step = 0; step < 60; ++step) {
        play(flow, step % 2 == 0 ? playing(0.8) : silence(), 100, step % 3 != 0);

        QVERIFY2(flow.travelled() >= last, qPrintable(QString::number(flow.travelled())));
        last = flow.travelled();
    }

    QVERIFY2(last > 0.0, qPrintable(QString::number(last)));
}

void TestInkFlow::holdsTheCoreStillUnlessAskedToWanderIt() {
    // The bug this was written for: a core that slid about the screen for
    // no reason anybody could hear, so the eye kept having to find it
    // again. It holds still now unless somebody asks for otherwise.
    InkFlow flow;

    InkSettings still;
    still.coreDrift = 0.0;
    flow.configure(still);

    const QPointF began = flow.core();

    play(flow, playing(1.0), 4000);
    QCOMPARE(flow.core(), began);

    play(flow, silence(), 4000, false);
    QCOMPARE(flow.core(), began);
}

void TestInkFlow::putsTheCoreWhereItWasPutAndSqueezesItThere() {
    InkFlow flow;

    InkSettings offCentre;
    offCentre.coreDrift = 0.0;
    offCentre.coreX = 0.2;
    offCentre.coreY = -0.15;
    flow.configure(offCentre);

    play(flow, playing(0.6), 2000);

    QCOMPARE(flow.core(), QPointF(0.2, -0.15));

    // What the music is allowed to do to it is squeeze it and stretch it,
    // which happens where it is rather than somewhere else.
    QVERIFY2(flow.coreStretch() > 0.0, qPrintable(QString::number(flow.coreStretch())));
    QCOMPARE(flow.core(), QPointF(0.2, -0.15));
}

void TestInkFlow::runsSlowAndHeldThroughSustainedSoundAndOnThroughStruck() {
    const auto ran = [](qreal character) {
        InkFlow flow;
        flow.configure(someInk());

        RhythmFrame frame = playing(0.0, 0.4, 0.4, 0.4);
        frame.music.intensity = 0.5;
        frame.music.character = character;

        play(flow, frame, 2500);
        return flow.flow();
    };

    const qreal held = ran(0.0);
    const qreal struck = ran(1.0);

    QVERIFY2(struck > held * 1.2,
             qPrintable(QString::number(struck) + QStringLiteral(" vs ") + QString::number(held)));

    // And held sound still moves. Ink that stopped would be a picture of
    // ink, and that is as true of a pad as of a pause.
    QVERIFY2(held > 0.0, qPrintable(QString::number(held)));
}

void TestInkFlow::throwsTheInkFarHarderOnADropThanOnABeat() {
    InkFlow onABeat;
    InkFlow onADrop;
    onABeat.configure(someInk());
    onADrop.configure(someInk());

    RhythmFrame beat = playing(1.0);
    RhythmFrame dropped = playing(1.0);
    dropped.music.drop = 1.0;

    // One frame of each. A drop that took a moment to arrive would be a
    // drop that arrived after it.
    onABeat.advance(beat, true, 16);
    onADrop.advance(dropped, true, 16);

    QVERIFY2(onADrop.burst() > onABeat.burst() * 2.0,
             qPrintable(QString::number(onADrop.burst()) + QStringLiteral(" vs ") +
                        QString::number(onABeat.burst())));

    QVERIFY2(onADrop.drop() > 0.9, qPrintable(QString::number(onADrop.drop())));

    // And it lets go far more slowly than the core lets go of a beat,
    // because a drop is a section arriving and not a bar.
    play(onABeat, silence(), 900, false);
    play(onADrop, silence(), 900, false);

    QVERIFY2(onADrop.drop() > onABeat.pulse() * 4.0,
             qPrintable(QString::number(onADrop.drop()) + QStringLiteral(" vs ") +
                        QString::number(onABeat.pulse())));
}

void TestInkFlow::lightsAFewSecondaryBurstsOnADropAndNotOnEveryOne() {
    InkFlow flow;

    InkSettings settings = someInk();
    settings.secondary = true;
    settings.secondaryStrength = 1.0;
    settings.secondaryFrom = 0.45;
    flow.configure(settings);

    play(flow, playing(0.3), 1000);
    QCOMPARE(flow.secondary(), 0.0);

    // A drop too small for one lights nothing.
    RhythmFrame small = playing(1.0);
    small.music.drop = 0.3;
    flow.advance(small, true, 16);
    QCOMPARE(flow.secondary(), 0.0);

    // One big enough lights them at once.
    RhythmFrame big = playing(1.0);
    big.music.drop = 0.8;
    flow.advance(big, true, 16);

    QCOMPARE(flow.secondary(), 1.0);
    const qreal first = flow.secondaryEpoch();

    // And the next frame of the same drop does not light another: without
    // a wait between them a drop held for a moment would leave the screen
    // full of them.
    flow.advance(big, true, 16);
    QVERIFY2(flow.secondary() < 1.0, qPrintable(QString::number(flow.secondary())));
    QCOMPARE(flow.secondaryEpoch(), first);

    // They are all but gone within about a second, and gone altogether
    // shortly after: a burst that never quite finishes is one the next
    // drop has to wait behind.
    play(flow, silence(), 1200, false);
    QVERIFY2(flow.secondary() < 0.05, qPrintable(QString::number(flow.secondary())));

    play(flow, silence(), 1200, false);
    QCOMPARE(flow.secondary(), 0.0);

    // A later drop lights a different handful, which is what the number
    // is for: the same one twice would be the same filaments twice.
    play(flow, playing(0.3), 600);
    flow.advance(big, true, 16);

    QCOMPARE(flow.secondary(), 1.0);
    QVERIFY(flow.secondaryEpoch() != first);
}

void TestInkFlow::turnsTheSecondaryBurstsOffWhenAskedTo() {
    InkFlow flow;

    InkSettings settings = someInk();
    settings.secondary = false;
    flow.configure(settings);

    RhythmFrame big = playing(1.0);
    big.music.drop = 1.0;

    play(flow, playing(0.3), 1000);
    flow.advance(big, true, 16);

    QCOMPARE(flow.secondary(), 0.0);
}

void TestInkFlow::wandersTheCoreWithoutLeavingThePaper() {
    InkFlow flow;
    flow.configure(someInk());

    const QPointF started = flow.core();
    qreal furthest = 0.0;
    bool moved = false;

    for (int step = 0; step < 200; ++step) {
        play(flow, playing(0.4), 200);

        const QPointF at = flow.core();
        furthest = std::max(furthest, std::hypot(at.x(), at.y()));

        if (std::hypot(at.x() - started.x(), at.y() - started.y()) > 0.01) {
            moved = true;
        }
    }

    QVERIFY(moved);

    // It wanders, but never so far that the ink is born off the edge.
    QVERIFY2(furthest <= InkFlow::kCoreReach + 1e-9, qPrintable(QString::number(furthest)));
}

void TestInkFlow::gathersItselfInWhenTheMusicStops() {
    InkFlow flow;
    flow.configure(someInk());

    play(flow, playing(0.8), 1000);
    QCOMPARE(flow.settle(), 0.0);

    // Filaments left hanging where they were read as a crash rather than
    // as a pause, so the ink draws itself back towards the core instead.
    play(flow, silence(), InkFlow::kGatherMs / 2, false);

    const qreal halfWay = flow.settle();
    QVERIFY2(halfWay > 0.2 && halfWay < 0.8, qPrintable(QString::number(halfWay)));

    // And it is all the way in before anything is allowed to stop
    // drawing it.
    play(flow, silence(), InkFlow::kGatherMs, false);
    QCOMPARE(flow.settle(), 1.0);
}

void TestInkFlow::goesOnBreathingWhileItIsGathered() {
    InkFlow flow;
    flow.configure(someInk());

    play(flow, playing(0.8), 500);
    play(flow, silence(), InkFlow::kGatherMs + 200, false);

    QCOMPARE(flow.settle(), 1.0);

    // Gathered is not stopped. It is a dot that goes on breathing for as
    // long as nothing plays -- a minute on, it is still breathing, and
    // still something whoever draws it has to keep drawing.
    play(flow, silence(), 60000, false);
    QCOMPARE(flow.settle(), 1.0);
    QVERIFY2(!flow.isAtRest(), "the gathered ink stopped breathing");

    qreal lowest = 1.0;
    qreal highest = 0.0;

    for (int step = 0; step < 12; ++step) {
        play(flow, silence(), 100, false);

        lowest = std::min(lowest, flow.clusterBreath());
        highest = std::max(highest, flow.clusterBreath());
    }

    QVERIFY2(highest - lowest > 0.05, qPrintable(QString::number(highest - lowest)));

    // The flow is slowed right down while it is gathered, so the cluster
    // settles instead of churning.
    const qreal gathered = flow.flow();

    InkFlow loose;
    loose.configure(someInk());
    play(loose, playing(0.0, 0.02, 0.02, 0.02), 1200);

    QVERIFY2(gathered < loose.flow(), qPrintable(QString::number(gathered)));
}

void TestInkFlow::burstsApartAgainWhenSomethingPlays() {
    InkFlow flow;
    flow.configure(someInk());

    play(flow, silence(), InkFlow::kGatherMs + 1000, false);
    QCOMPARE(flow.settle(), 1.0);

    // A song starting should look like the cluster bursting, not like it
    // slowly changing its mind, so it comes apart faster than it gathered.
    play(flow, playing(0.9), InkFlow::kGatherMs / 3);

    QCOMPARE(flow.settle(), 0.0);
    QVERIFY(!flow.isAtRest());
}

void TestInkFlow::settlesWhenTheMusicStops() {
    InkFlow flow;
    flow.configure(someInk());

    play(flow, playing(0.9), 1000);
    QVERIFY(!flow.isAtRest());

    // Nothing is listening any more, so nothing is held however loud the
    // last frame was: everything it was fed lets go, and the ink gathers
    // into the dot instead.
    play(flow, playing(1.0), InkFlow::kGatherMs + 4000, false);

    QCOMPARE(flow.settle(), 1.0);
    QCOMPARE(flow.burst(), 0.0);
    QCOMPARE(flow.detail(), 0.0);

    // But it is never at rest. A stopped song leaves a dot breathing at
    // the core, not a picture of one.
    QVERIFY(!flow.isAtRest());

    // The curl keeps its floor rather than going to nothing. That floor is
    // what a quiet passage drifts on; with the ink gathered, the dot is
    // what is drawn and the flow under it is set aside.
    QVERIFY2(flow.turbulence() > 0.0, qPrintable(QString::number(flow.turbulence())));
    QVERIFY2(flow.turbulence() < 0.4, qPrintable(QString::number(flow.turbulence())));
}

void TestInkFlow::refusesSettingsThatAreNotInk() {
    InkFlow flow;
    flow.configure(someInk());

    const qreal was = flow.settings().flowSpeed;

    InkSettings broken = someInk();
    broken.flowSpeed = 0.0;
    flow.configure(broken);

    // Ink that does not flow is not ink, so the settings it had are kept.
    QCOMPARE(flow.settings().flowSpeed, was);
}

QTEST_MAIN(TestInkFlow)
#include "tst_ink_flow.moc"
