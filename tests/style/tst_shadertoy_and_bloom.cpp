#include "core/i_rhythm_source.h"
#include "style/property_schema.h"
#include "style/shadertoy_clock.h"
#include "style/style_document.h"
#include "style/style_model.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QTest>
#include <QVariantMap>

using lw::core::RhythmFrame;
using lw::style::ShadertoyClock;
using lw::style::StyleDocument;
using lw::style::StyleModel;
using lw::style::styleSchema;

namespace {

[[nodiscard]] RhythmFrame heard() {
    RhythmFrame frame;
    frame.shadertoyFft = QList<float>(ShadertoyClock::kWidth, 0.25F);
    frame.shadertoyWave = QList<float>(ShadertoyClock::kWidth, 0.75F);
    frame.kick = 0.5;
    frame.snare = 0.25;
    frame.hat = 0.125;
    frame.beatStrength = 1.5;  // more than full: handed over as full
    return frame;
}

[[nodiscard]] QVariantMap elementOfType(const StyleModel& model, const char* type) {
    for (const QVariant& entry : model.elements()) {
        const QVariantMap element = entry.toMap();
        if (element.value(QStringLiteral("type")).toString() == QString::fromUtf8(type)) {
            return element;
        }
    }
    return {};
}

}  // namespace

// The two things added under the scene: a shader from Shadertoy with its
// clock and its sound, and a bloom over everything. Neither is in any scene
// until a theme or the user puts it there.
class TestShadertoyAndBloom : public QObject {
    Q_OBJECT

private slots:
    void theClockRunsOnlyWhileTheSongPlays();
    void theClockRunsAtTheSpeedItIsGiven();
    void theSoundIsSilentWhenNothingIsHeard();
    void handsTheSoundOverAsShadertoyLaysItOut();
    void handsOutNoMorePicturesThanItIsAllowed();
    void handsOutPicturesThatAddUpToTheSong();
    void handsOutTheSameSoundBetweenPictures();

    void bothAreLayersTheEditorKnows();
    void thereIsNoBloomUntilOneIsAdded();
    void aBloomIsReadAndIsNotDrawnAsAnElement();
    void aShaderInTheSceneCarriesItsClockAndSound();
    void aShaderMovesWithTheSong();
};

void TestShadertoyAndBloom::theClockRunsOnlyWhileTheSongPlays() {
    ShadertoyClock clock;
    clock.advance(heard(), true, true, 500);
    QCOMPARE(clock.time(), 0.5);
    QCOMPARE(clock.frameCount(), 1);
    QVERIFY(!clock.isAtRest());

    // Paused: it stands where it was, so the shader picks up from there.
    clock.advance(heard(), true, false, 500);
    QCOMPARE(clock.time(), 0.5);
    QCOMPARE(clock.timeDelta(), 0.0);
    QCOMPARE(clock.frameCount(), 1);
    QVERIFY(clock.isAtRest());
}

void TestShadertoyAndBloom::theClockRunsAtTheSpeedItIsGiven() {
    ShadertoyClock clock;
    clock.setSpeed(2.0);
    clock.advance(heard(), true, true, 250);
    QCOMPARE(clock.time(), 0.5);
    QCOMPARE(clock.timeDelta(), 0.5);
}

void TestShadertoyAndBloom::handsOutNoMorePicturesThanItIsAllowed() {
    // Ten seconds of a sixty a second screen, whose steps come as 16 and
    // 17 milliseconds, and of a 144 a second one.
    for (const QList<int>& steps : {QList<int>{16, 17, 17}, QList<int>{7}}) {
        ShadertoyClock clock;
        clock.setFrameRate(30);

        int elapsed = 0;
        int changes = 0;
        qreal shown = clock.time();
        while (elapsed < 10000) {
            for (const int step : steps) {
                clock.advance(heard(), true, true, step);
                elapsed += step;
                if (clock.time() != shown) {
                    ++changes;
                    shown = clock.time();
                }
            }
        }

        QVERIFY2(changes >= 297 && changes <= 303, qPrintable(QString::number(changes)));
        QCOMPARE(clock.frameCount(), changes);
    }

    // Nought: one every step, as before there was a limit.
    ShadertoyClock every;
    for (int step = 0; step < 10; ++step) {
        every.advance(heard(), true, true, 16);
    }
    QCOMPARE(every.frameCount(), 10);
}

void TestShadertoyAndBloom::handsOutPicturesThatAddUpToTheSong() {
    ShadertoyClock clock;
    clock.setFrameRate(30);

    // The step between pictures is all the time since the last, not the
    // last step of the scene's.
    clock.advance(heard(), true, true, 17);
    clock.advance(heard(), true, true, 16);
    clock.advance(heard(), true, true, 17);
    const qreal first = clock.time();
    clock.advance(heard(), true, true, 17);
    clock.advance(heard(), true, true, 16);
    QVERIFY(clock.time() > first);
    QVERIFY(qAbs(clock.timeDelta() - (clock.time() - first)) < 1e-9);
    QVERIFY(qAbs(clock.time() - 0.067) < 1e-9);
}

void TestShadertoyAndBloom::handsOutTheSameSoundBetweenPictures() {
    ShadertoyClock clock;
    clock.setFrameRate(30);
    clock.advance(heard(), true, true, 34);
    const QList<float> before = clock.audio();

    // Something else heard, but not yet time for a picture.
    clock.advance(RhythmFrame{}, false, true, 16);
    QCOMPARE(clock.audio(), before);
}

void TestShadertoyAndBloom::theSoundIsSilentWhenNothingIsHeard() {
    // Not moved on at all yet.
    {
        const ShadertoyClock clock;
        const QList<float> audio = clock.audio();
        QCOMPARE(audio.size(), ShadertoyClock::kAudioSize);
        QCOMPARE(audio.first(), 0.0F);
        QCOMPARE(audio.at(2 * ShadertoyClock::kWidth - 1), 0.5F);
        QCOMPARE(audio.last(), 0.0F);
    }

    // Moved on with nothing listening, whatever the frame says.
    {
        ShadertoyClock clock;
        clock.advance(heard(), false, true, 16);
        const QList<float> audio = clock.audio();
        QCOMPARE(audio.at(10), 0.0F);
        QCOMPARE(audio.at(ShadertoyClock::kWidth + 10), 0.5F);
        for (int drum = 0; drum < ShadertoyClock::kDrums; ++drum) {
            QCOMPARE(audio.at(2 * ShadertoyClock::kWidth + drum), 0.0F);
        }
    }
}

void TestShadertoyAndBloom::handsTheSoundOverAsShadertoyLaysItOut() {
    ShadertoyClock clock;
    clock.advance(heard(), true, true, 16);

    // Spectrum first, then the waveform.
    const QList<float> audio = clock.audio();
    QCOMPARE(audio.size(), ShadertoyClock::kAudioSize);
    QCOMPARE(audio.at(0), 0.25F);
    QCOMPARE(audio.at(ShadertoyClock::kWidth - 1), 0.25F);
    QCOMPARE(audio.at(ShadertoyClock::kWidth), 0.75F);
    QCOMPARE(audio.at(2 * ShadertoyClock::kWidth - 1), 0.75F);

    // Then the drums: kick, snare, hi-hat, beat.
    const int drums = 2 * ShadertoyClock::kWidth;
    QCOMPARE(audio.at(drums), 0.5F);
    QCOMPARE(audio.at(drums + 1), 0.25F);
    QCOMPARE(audio.at(drums + 2), 0.125F);
    QCOMPARE(audio.at(drums + 3), 1.0F);
}

void TestShadertoyAndBloom::bothAreLayersTheEditorKnows() {
    const auto* shadertoy = styleSchema().layer(QString::fromUtf8(lw::style::kShadertoyType));
    QVERIFY(shadertoy != nullptr);
    QVERIFY(shadertoy->property(QStringLiteral("shader")) != nullptr);
    QVERIFY(shadertoy->property(QStringLiteral("speed")) != nullptr);

    // Both cost-cutting settings start where nothing is cut, so a theme
    // that never mentions them draws as it always did.
    QCOMPARE(shadertoy->defaults().value(QStringLiteral("renderScale")).toReal(), 1.0);
    QCOMPARE(shadertoy->defaults().value(QStringLiteral("fps")).toInt(), 0);

    // No Buffer A unless one is named: one pass, as before there could be
    // two.
    QVERIFY(shadertoy->property(QStringLiteral("bufferA")) != nullptr);
    QVERIFY(shadertoy->defaults().value(QStringLiteral("bufferA")).toString().isEmpty());
    QCOMPARE(shadertoy->defaults().value(QStringLiteral("shader")).toString(),
             QStringLiteral("builtin:spectrum"));

    const auto* bloom = styleSchema().layer(QString::fromUtf8(lw::style::kBloomType));
    QVERIFY(bloom != nullptr);
    QVERIFY(bloom->property(QStringLiteral("intensity")) != nullptr);
    QVERIFY(bloom->property(QStringLiteral("threshold")) != nullptr);
    QVERIFY(bloom->property(QStringLiteral("radius")) != nullptr);
    QVERIFY(!bloom->inEveryScene);
}

void TestShadertoyAndBloom::thereIsNoBloomUntilOneIsAdded() {
    StyleModel model;
    model.setDocument(StyleDocument::defaults());
    QCOMPARE(model.bloom().value(QStringLiteral("present")).toBool(), false);
}

void TestShadertoyAndBloom::aBloomIsReadAndIsNotDrawnAsAnElement() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kBloomType));
    QVERIFY(!id.isEmpty());
    QVERIFY(scene.setValue(id, QStringLiteral("intensity"), 1.2));

    StyleModel model;
    model.setDocument(scene);

    const QVariantMap bloom = model.bloom();
    QCOMPARE(bloom.value(QStringLiteral("present")).toBool(), true);
    QCOMPARE(bloom.value(QStringLiteral("intensity")).toReal(), 1.2);
    QVERIFY(bloom.contains(QStringLiteral("threshold")));
    QVERIFY(bloom.contains(QStringLiteral("radius")));

    // A pass over the scene, not a thing in it.
    QVERIFY(elementOfType(model, lw::style::kBloomType).isEmpty());

    // Switched off, it is not there.
    QVERIFY(scene.setLayerEnabled(id, false));
    model.setDocument(scene);
    QCOMPARE(model.bloom().value(QStringLiteral("present")).toBool(), false);
}

void TestShadertoyAndBloom::aShaderInTheSceneCarriesItsClockAndSound() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kShadertoyType)).isEmpty());

    StyleModel model;
    model.setDocument(scene);
    model.setPlaying(true);
    for (int frame = 0; frame < 30; ++frame) {
        model.advance(16);
    }

    const QVariantMap toy = elementOfType(model, lw::style::kShadertoyType);
    QVERIFY(!toy.isEmpty());
    QCOMPARE(toy.value(QStringLiteral("shader")).toString(), QStringLiteral("builtin:spectrum"));
    QVERIFY(toy.value(QStringLiteral("time")).toReal() > 0.4);
    QVERIFY(toy.value(QStringLiteral("frameCount")).toInt() > 0);
    QCOMPARE(toy.value(QStringLiteral("audio")).value<QList<float>>().size(),
             ShadertoyClock::kAudioSize);
}

void TestShadertoyAndBloom::aShaderMovesWithTheSong() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.movesOnItsOwn());

    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kShadertoyType)).isEmpty());
    QVERIFY(scene.movesOnItsOwn());
    QVERIFY(scene.followsTheMusic());

    // Moving with nothing playing, and its clock running: a paused song
    // does not freeze it.
    StyleModel model;
    model.setDocument(scene);
    QVERIFY(model.isMoving());
    QCOMPARE(model.isPlaying(), false);
}

QTEST_GUILESS_MAIN(TestShadertoyAndBloom)
#include "tst_shadertoy_and_bloom.moc"
