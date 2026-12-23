#include "core/i_rhythm_source.h"
#include "style/property_schema.h"
#include "style/reaction.h"
#include "style/reaction_engine.h"
#include "style/style_document.h"

#include <QObject>
#include <QString>
#include <QTest>
#include <QVariantMap>

using lw::core::RhythmFrame;
using lw::style::Reaction;
using lw::style::ReactionCurve;
using lw::style::ReactionEngine;
using lw::style::ReactionSource;
using lw::style::StyleDocument;
using lw::style::styleSchema;

namespace {

// A scene with one heart in it, which is the simplest thing a reaction can
// be put on.
[[nodiscard]] StyleDocument sceneWithAHeart(QString& heartId) {
    StyleDocument scene = StyleDocument::defaults();
    heartId = scene.addElement(QString::fromUtf8(lw::style::kPixelHeartType));
    return scene;
}

[[nodiscard]] RhythmFrame playing(qreal bass, qreal beat = 0.0) {
    RhythmFrame frame;
    frame.bass = bass;
    frame.beatStrength = beat;
    frame.bins = {0.1, 0.9, 0.2};
    frame.tempoPhase = 0.25;
    return frame;
}

// Moves the engine on in the steps a real one would take, which is however
// often the analysis answers.
void play(ReactionEngine& engine, const RhythmFrame& frame, int milliseconds, bool active = true) {
    constexpr int kStepMs = 10;

    for (int done = 0; done < milliseconds; done += kStepMs) {
        engine.advance(frame, active, kStepMs);
    }
}

}  // namespace

// What the music does to a scene.
//
// Everything here is measured rather than watched: the engine is moved on in
// steps of a known size, so an attack of forty milliseconds can be asked
// whether it took forty milliseconds.
class TestReactionEngine : public QObject {
    Q_OBJECT

private slots:
    void leavesAPropertyAloneWithNoReactionOnIt();
    void carriesAPropertyTowardsTheMusic();
    void risesFasterWithAShorterAttack();
    void fallsSlowlyAfterTheSoundStops();
    void decaysToNothingWhenNothingIsListening();

    void takesAwayWhenTheAmountIsNegative();
    void addsUpTwoReactionsOnOneProperty();
    void holdsThePropertyInsideItsRange();

    void followsWhicheverSourceItWasGiven_data();
    void followsWhicheverSourceItWasGiven();
    void readsNothingFromABandNobodyIsMeasuring();

    void easesTheSmoothCurveAndNotTheLinearOne();
    void ignoresAReactionOnAPropertyThatIsNotThere();
    void ignoresAReactionOnSomethingThatIsNotANumber();
    void keepsIntegerPropertiesWhole();

    void forgetsEverythingWhenReset();
    void keepsTheEnvelopesOfReactionsThatAreStillThere();
};

void TestReactionEngine::leavesAPropertyAloneWithNoReactionOnIt() {
    QString heart;
    ReactionEngine engine;
    engine.setDocument(sceneWithAHeart(heart));

    play(engine, playing(1.0), 500);

    const QVariantMap drawn = engine.resolved(heart);
    QCOMPARE(drawn.value(QStringLiteral("size")).toDouble(), 0.3);
}

void TestReactionEngine::carriesAPropertyTowardsTheMusic() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction reaction;
    reaction.property = QStringLiteral("size");
    reaction.source = ReactionSource::Bass;
    reaction.amount = 0.2;
    reaction.curve = ReactionCurve::Linear;
    QVERIFY(scene.addReaction(heart, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);

    play(engine, playing(1.0), 400);

    // Most of the way there after ten attacks.
    QVERIFY2(engine.envelopeOf(heart, 0) > 0.95,
             qPrintable(QString::number(engine.envelopeOf(heart, 0))));

    const qreal size = engine.resolved(heart).value(QStringLiteral("size")).toDouble();
    QVERIFY2(size > 0.49 && size <= 0.5, qPrintable(QString::number(size)));
}

void TestReactionEngine::risesFasterWithAShorterAttack() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction quick;
    quick.property = QStringLiteral("size");
    quick.amount = 0.1;
    quick.attackMs = 20;
    QVERIFY(scene.addReaction(heart, quick));

    Reaction slow = quick;
    slow.attackMs = 400;
    QVERIFY(scene.addReaction(heart, slow));

    ReactionEngine engine;
    engine.setDocument(scene);

    play(engine, playing(1.0), 60);

    QVERIFY2(engine.envelopeOf(heart, 0) > engine.envelopeOf(heart, 1) * 2.0,
             qPrintable(QStringLiteral("%1 against %2")
                            .arg(engine.envelopeOf(heart, 0))
                            .arg(engine.envelopeOf(heart, 1))));
}

void TestReactionEngine::fallsSlowlyAfterTheSoundStops() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction reaction;
    reaction.property = QStringLiteral("size");
    reaction.amount = 0.2;
    reaction.attackMs = 20;
    reaction.releaseMs = 600;
    QVERIFY(scene.addReaction(heart, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);

    play(engine, playing(1.0), 200);
    const qreal loud = engine.envelopeOf(heart, 0);

    // The music drops to nothing, but the sound is still being listened to.
    play(engine, playing(0.0), 100);
    const qreal justAfter = engine.envelopeOf(heart, 0);

    QVERIFY(loud > 0.9);
    QVERIFY2(justAfter > 0.5 && justAfter < loud, qPrintable(QString::number(justAfter)));
}

void TestReactionEngine::decaysToNothingWhenNothingIsListening() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction reaction;
    reaction.property = QStringLiteral("size");
    reaction.amount = 0.3;
    reaction.releaseMs = 200;
    QVERIFY(scene.addReaction(heart, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);

    play(engine, playing(1.0), 300);
    QVERIFY(engine.envelopeOf(heart, 0) > 0.5);

    // Whatever the last frame said, nothing is listening now.
    play(engine, playing(1.0), 2000, false);

    QCOMPARE(engine.envelopeOf(heart, 0), 0.0);
    QCOMPARE(engine.resolved(heart).value(QStringLiteral("size")).toDouble(), 0.3);
}

void TestReactionEngine::takesAwayWhenTheAmountIsNegative() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction reaction;
    reaction.property = QStringLiteral("opacity");
    reaction.amount = -0.5;
    reaction.curve = ReactionCurve::Linear;
    QVERIFY(scene.addReaction(heart, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);

    play(engine, playing(1.0), 400);

    // The same reaction the other way round: it fades on the bass rather
    // than brightening.
    const qreal opacity = engine.resolved(heart).value(QStringLiteral("opacity")).toDouble();
    QVERIFY2(opacity > 0.39 && opacity < 0.41, qPrintable(QString::number(opacity)));
}

void TestReactionEngine::addsUpTwoReactionsOnOneProperty() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction bass;
    bass.property = QStringLiteral("size");
    bass.source = ReactionSource::Bass;
    bass.amount = 0.1;
    bass.curve = ReactionCurve::Linear;
    QVERIFY(scene.addReaction(heart, bass));

    Reaction beat = bass;
    beat.source = ReactionSource::Beat;
    beat.amount = 0.2;
    QVERIFY(scene.addReaction(heart, beat));

    ReactionEngine engine;
    engine.setDocument(scene);

    play(engine, playing(1.0, 1.0), 400);

    // Anything more elaborate than one reaction is two reactions, so they
    // have to add up.
    const qreal size = engine.resolved(heart).value(QStringLiteral("size")).toDouble();
    QVERIFY2(size > 0.59 && size < 0.61, qPrintable(QString::number(size)));
}

void TestReactionEngine::holdsThePropertyInsideItsRange() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction reaction;
    reaction.property = QStringLiteral("opacity");
    reaction.amount = 5.0;
    QVERIFY(scene.addReaction(heart, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);

    play(engine, playing(1.0), 600);

    // Opacity stops at one however hard the music pushes.
    QCOMPARE(engine.resolved(heart).value(QStringLiteral("opacity")).toDouble(), 1.0);
}

void TestReactionEngine::followsWhicheverSourceItWasGiven_data() {
    QTest::addColumn<int>("source");
    QTest::addColumn<qreal>("expected");

    QTest::newRow("bass") << static_cast<int>(ReactionSource::Bass) << 0.8;
    QTest::newRow("beat") << static_cast<int>(ReactionSource::Beat) << 0.5;
    QTest::newRow("tempo phase") << static_cast<int>(ReactionSource::TempoPhase) << 0.25;
    QTest::newRow("a band") << static_cast<int>(ReactionSource::Bin) << 0.9;
}

void TestReactionEngine::followsWhicheverSourceItWasGiven() {
    QFETCH(int, source);
    QFETCH(qreal, expected);

    Reaction reaction;
    reaction.source = static_cast<ReactionSource>(source);
    reaction.bin = 1;

    RhythmFrame frame = playing(0.8, 0.5);

    QCOMPARE(ReactionEngine::valueOf(frame, reaction), expected);
}

void TestReactionEngine::readsNothingFromABandNobodyIsMeasuring() {
    Reaction reaction;
    reaction.source = ReactionSource::Bin;
    reaction.bin = 40;

    // A scene made for sixty-four bands on a machine analysing three.
    QCOMPARE(ReactionEngine::valueOf(playing(1.0), reaction), 0.0);
}

void TestReactionEngine::easesTheSmoothCurveAndNotTheLinearOne() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction smooth;
    smooth.property = QStringLiteral("size");
    smooth.amount = 0.4;
    smooth.attackMs = 200;
    smooth.curve = ReactionCurve::Smooth;
    QVERIFY(scene.addReaction(heart, smooth));

    StyleDocument straight = scene;
    QList<Reaction> linearOnly = straight.reactions(heart);
    linearOnly[0].curve = ReactionCurve::Linear;
    QVERIFY(straight.setReactions(heart, linearOnly));

    ReactionEngine eased;
    eased.setDocument(scene);

    ReactionEngine plain;
    plain.setDocument(straight);

    // Early on, where half an envelope through a smooth curve is less than
    // half the effect.
    play(eased, playing(1.0), 100);
    play(plain, playing(1.0), 100);

    const qreal easedSize = eased.resolved(heart).value(QStringLiteral("size")).toDouble();
    const qreal plainSize = plain.resolved(heart).value(QStringLiteral("size")).toDouble();

    QVERIFY2(easedSize < plainSize,
             qPrintable(QStringLiteral("%1 against %2").arg(easedSize).arg(plainSize)));
}

void TestReactionEngine::ignoresAReactionOnAPropertyThatIsNotThere() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction reaction;
    reaction.property = QStringLiteral("sparkles");
    reaction.amount = 1.0;
    QVERIFY(scene.addReaction(heart, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);

    // Kept in the document, because the file may have been written by a
    // later version; it simply does nothing here.
    play(engine, playing(1.0), 300);
    QVERIFY(!engine.resolved(heart).contains(QStringLiteral("sparkles")));
}

void TestReactionEngine::ignoresAReactionOnSomethingThatIsNotANumber() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction reaction;
    reaction.property = QStringLiteral("color");
    reaction.amount = 1.0;
    QVERIFY(scene.addReaction(heart, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);

    play(engine, playing(1.0), 300);

    QCOMPARE(engine.resolved(heart).value(QStringLiteral("color")),
             scene.resolved(heart).value(QStringLiteral("color")));
}

void TestReactionEngine::keepsIntegerPropertiesWhole() {
    StyleDocument scene = StyleDocument::defaults();
    const QString lyrics = QString::fromUtf8(lw::style::kLyricsLayerId);

    Reaction reaction;
    reaction.property = QStringLiteral("fontSizePx");
    reaction.amount = 20.0;
    reaction.curve = ReactionCurve::Linear;
    QVERIFY(scene.addReaction(lyrics, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);

    play(engine, playing(1.0), 400);

    const QVariant size = engine.resolved(lyrics).value(QStringLiteral("fontSizePx"));
    QCOMPARE(size.typeId(), QMetaType::Int);
    QVERIFY2(size.toInt() >= 67 && size.toInt() <= 68, qPrintable(size.toString()));
}

void TestReactionEngine::forgetsEverythingWhenReset() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction reaction;
    reaction.property = QStringLiteral("size");
    reaction.amount = 0.2;
    QVERIFY(scene.addReaction(heart, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);
    play(engine, playing(1.0), 300);

    engine.reset();

    QCOMPARE(engine.envelopeOf(heart, 0), 0.0);
}

void TestReactionEngine::keepsTheEnvelopesOfReactionsThatAreStillThere() {
    QString heart;
    StyleDocument scene = sceneWithAHeart(heart);

    Reaction reaction;
    reaction.property = QStringLiteral("size");
    reaction.amount = 0.2;
    QVERIFY(scene.addReaction(heart, reaction));

    ReactionEngine engine;
    engine.setDocument(scene);
    play(engine, playing(1.0), 300);

    const qreal carried = engine.envelopeOf(heart, 0);

    // Something else is added to the scene. What was already moving keeps
    // moving rather than jumping back to where it started.
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kSpectrumType)).isEmpty());
    engine.setDocument(scene);

    QCOMPARE(engine.envelopeOf(heart, 0), carried);
}

QTEST_APPLESS_MAIN(TestReactionEngine)

#include "tst_reaction_engine.moc"
