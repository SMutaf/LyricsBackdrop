#include "core/i_rhythm_source.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "style/style_model.h"

#include <QAbstractItemModel>
#include <QColor>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QTest>
#include <QVariantMap>

using lw::style::LayerSchema;
using lw::style::PropertySpec;
using lw::style::StyleDocument;
using lw::style::StyleModel;
using lw::style::styleSchema;

namespace {

const QString kLyrics = QStringLiteral("lyrics");
const QString kBackground = QStringLiteral("background");

// Music, as the model is handed it: whatever the test says it is.
class Speakers final : public lw::core::IRhythmSource {
public:
    void play(qreal bass, qreal mid, qreal treble) {
        lw::core::RhythmFrame frame;
        frame.bass = bass;
        frame.mid = mid;
        frame.treble = treble;

        // The spectrum the analyser always sends along with the three
        // bands, and what those bands cover.
        frame.binLowHz = 30.0;
        frame.binHighHz = 16000.0;

        for (int bin = 0; bin < 12; ++bin) {
            frame.bins.append(bin < 4 ? bass : (bin < 8 ? mid : treble));
        }

        setFrame(frame);
        setActive(true);
    }

    void stop() {
        setActive(false);
    }
};

// What one ink layer in the scene is saying this frame.
[[nodiscard]] qreal inkValue(const StyleModel& model, const QString& key) {
    for (const QVariant& entry : model.elements()) {
        const QVariantMap element = entry.toMap();
        if (element.value(QStringLiteral("type")).toString() ==
            QString::fromUtf8(lw::style::kInkType)) {
            return element.value(key).toReal();
        }
    }

    return 0.0;
}

[[nodiscard]] QJsonObject jsonFrom(const QByteArray& text) {
    return QJsonDocument::fromJson(text).object();
}

}  // namespace

class TestStyleModel : public QObject {
    Q_OBJECT

private slots:
    void startsOnTheDefaults();
    void everyPropertyInTheSchemaReachesTheView();
    void offersEveryLayerByName();

    void offersTheSceneInTheOrderItIsDrawn();
    void saysWhichSideOfTheWordsEachElementIsOn();
    void offersWhatSitsSomewhereToBeDragged();
    void wavesAPathAsTheSceneGoesOn();
    void standsStillWithNothingBoundToTheMusic();
    void keepsDrawingUntilTheInkHasDrawnItselfIn();
    void burstsTheInkApartAgainWhenTheMusicComesBack();
    void followsTheMusicWithStringsInTheSceneAndNoReactions();
    void saysWhatEachStringIsDoing();
    void keepsTheSameRowsWhileOnlyTheNumbersChange();
    void turnsARecordWhileSomethingIsPlaying();
    void letsARecordRunDownRatherThanStoppingIt();
    void offersTheTwoLayersTheViewDrawsOnTheirOwn();
    void saysWhetherALayerIsOn();
    void coloursArriveAsColours();

    void reportsOneChangeForAWholeDocument();
    void saysNothingWhenTheDocumentIsUnchanged();

    void readsADocumentThatArrivedAsData();
    void readsAThemeFromBeforeTheDocument();
    void goesBackToTheDefaultsForNothingAtAll();
    void readsOneValueOnItsOwn();
};

void TestStyleModel::startsOnTheDefaults() {
    const StyleModel model;

    QCOMPARE(model.name(), QStringLiteral("Default"));
    QCOMPARE(model.lyrics().value(QStringLiteral("fontSizePx")).toInt(), 48);
}

void TestStyleModel::everyPropertyInTheSchemaReachesTheView() {
    // One of every kind the schema declares, so that every property the
    // editor could ever offer is in the scene being asked about.
    StyleDocument scene = StyleDocument::defaults();
    for (const LayerSchema& layer : styleSchema().layers()) {
        if (!layer.inEveryScene) {
            QVERIFY2(!scene.addElement(layer.type).isEmpty(), qPrintable(layer.type));
        }
    }

    StyleModel model;
    model.setDocument(scene);

    const QVariantMap layers = model.layers();

    // This is the architecture requirement, as a test: a property is readable
    // by the QML the moment it is in the schema. Nothing here and nothing in
    // the view has to be touched for a new one, so this failing means a
    // property was added somewhere the editor and the view cannot see.
    for (const LayerSchema& layer : styleSchema().layers()) {
        const QVariantMap values = layers.value(layer.type).toMap();

        QVERIFY2(!values.isEmpty(), qPrintable(layer.type));

        for (const PropertySpec& spec : layer.properties) {
            QVERIFY2(values.contains(spec.key),
                     qPrintable(layer.type + QLatin1Char('.') + spec.key));
        }
    }
}

void TestStyleModel::offersEveryLayerByName() {
    const StyleModel model;
    const QVariantMap layers = model.layers();

    // What the scene holds, not what the schema could hold.
    QCOMPARE(layers.size(), 2);
    QVERIFY(layers.contains(kLyrics));
    QVERIFY(layers.contains(kBackground));
}

void TestStyleModel::followsTheMusicWithStringsInTheSceneAndNoReactions() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kStringsType)).isEmpty());
    QVERIFY2(!scene.hasAnyReaction(), "the strings were given a reaction by somebody");

    StyleModel model;
    model.setDocument(scene);

    // A set of strings is plucked by what it hears rather than by a binding,
    // so a scene holding one follows the music with nothing bound to
    // anything. Without this the strings never move at all.
    QVERIFY(model.isReacting());
    QVERIFY(!model.isMoving());

    Speakers speakers;
    model.setRhythmSource(&speakers);
    speakers.play(0.1, 0.1, 0.1);

    QVERIFY(model.isMoving());

    speakers.stop();
    model.advance(16);

    // It carries on until the last string is straight again, rather than
    // freezing bent where the music left it.
    int frames = 0;
    while (model.isMoving() && frames < 2000) {
        model.advance(16);
        ++frames;
    }

    QVERIFY2(!model.isMoving(), "the scene never settled");
    QVERIFY(model.areStringsAtRest());
}

void TestStyleModel::keepsDrawingUntilTheInkHasDrawnItselfIn() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kInkType)).isEmpty());

    StyleModel model;
    model.setDocument(scene);

    Speakers speakers;
    model.setRhythmSource(&speakers);
    speakers.play(0.6, 0.5, 0.4);

    QVERIFY(model.isMoving());

    // Let it run for a moment so there is ink out on the paper to draw in.
    for (int frame = 0; frame < 120; ++frame) {
        model.advance(16);
    }

    speakers.stop();
    model.advance(16);

    // The bug this was written for: every other engine was asked whether
    // it had finished letting go and the ink was not, so the scene stopped
    // drawing the instant the song paused and left the filaments frozen in
    // mid-air, visibly on their way somewhere. The settle it had been
    // given never once ran.
    QVERIFY2(model.isMoving(), "the scene stopped the moment the music did");
    QVERIFY(!model.isInkAtRest());

    // And once it has drawn itself in, it goes on being drawn: what a
    // paused song leaves is a dot breathing at the core, and a dot that
    // stopped breathing would be the same freeze a few seconds later.
    for (int frame = 0; frame < 2000; ++frame) {
        model.advance(16);
    }

    QVERIFY2(model.isMoving(), "the gathered ink stopped breathing");
    QVERIFY(!model.isInkAtRest());
}

void TestStyleModel::burstsTheInkApartAgainWhenTheMusicComesBack() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kInkType)).isEmpty());

    StyleModel model;
    model.setDocument(scene);

    Speakers speakers;
    model.setRhythmSource(&speakers);
    speakers.play(0.6, 0.5, 0.4);

    for (int frame = 0; frame < 120; ++frame) {
        model.advance(16);
    }

    // Paused, and most of the way gathered.
    speakers.stop();
    for (int frame = 0; frame < 150; ++frame) {
        model.advance(16);
    }

    const qreal gathered = inkValue(model, QStringLiteral("settle"));
    QVERIFY2(gathered > 0.5, qPrintable(QString::number(gathered)));

    // And playing again. The cluster comes apart quickly rather than
    // slowly changing its mind.
    speakers.play(0.6, 0.5, 0.4);
    for (int frame = 0; frame < 40; ++frame) {
        model.advance(16);
    }

    const qreal apart = inkValue(model, QStringLiteral("settle"));
    QVERIFY2(
        apart < gathered * 0.5,
        qPrintable(QString::number(apart) + QStringLiteral(" from ") + QString::number(gathered)));
}

void TestStyleModel::saysWhatEachStringIsDoing() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(!id.isEmpty());
    QVERIFY(scene.setValue(id, QStringLiteral("count"), 4));

    Speakers speakers;

    StyleModel model;
    model.setDocument(scene);
    model.setRhythmSource(&speakers);

    // Quiet, so that the loud frame after it is a jump and not a level.
    speakers.play(0.02, 0.02, 0.02);
    for (int frame = 0; frame < 20; ++frame) {
        model.advance(16);
    }

    speakers.play(0.9, 0.9, 0.9);
    model.advance(16);

    QVariantList strings;
    for (const QVariant& entry : model.elements()) {
        const QVariantMap element = entry.toMap();
        if (element.value(QStringLiteral("type")).toString() ==
            QString::fromUtf8(lw::style::kStringsType)) {
            strings = element.value(QStringLiteral("strings")).toList();
        }
    }

    // One entry per string: how far it swings, how faint it is, and the
    // wave every one of them shares. What colour it is drawn in is not
    // here: that is worked out where the album art and the wallpaper are
    // known, which is in the view.
    QCOMPARE(strings.size(), 4);

    bool moving = false;
    qreal phaseOne = 0.0;
    bool first = true;

    for (const QVariant& entry : strings) {
        const QVariantMap state = entry.toMap();

        QVERIFY(state.contains(QStringLiteral("amplitude")));
        QVERIFY(!state.contains(QStringLiteral("color")));
        QVERIFY(state.value(QStringLiteral("fade")).toReal() > 0.0);

        // The same wave for all of them, which is what keeps a set of
        // strings one thing rather than several.
        if (first) {
            phaseOne = state.value(QStringLiteral("phaseOne")).toReal();
            first = false;
        } else {
            QCOMPARE(state.value(QStringLiteral("phaseOne")).toReal(), phaseOne);
        }

        moving = moving || state.value(QStringLiteral("energy")).toReal() > 0.0;
    }

    QVERIFY2(moving, "the music moved nothing");
}

void TestStyleModel::keepsTheSameRowsWhileOnlyTheNumbersChange() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kRecordType)).isEmpty());

    StyleModel model;
    model.setDocument(scene);
    model.setPlaying(true);

    QAbstractItemModel* rows = model.scene();
    QVERIFY(rows != nullptr);
    QCOMPARE(rows->rowCount(), 1);

    QSignalSpy reset(rows, &QAbstractItemModel::modelReset);
    QSignalSpy changed(rows, &QAbstractItemModel::dataChanged);

    for (int frame = 0; frame < 30; ++frame) {
        model.advance(16);
    }

    // A scene that moves is handed over on every frame. The rows are the
    // same rows, so whoever is drawing them keeps what it built instead of
    // building a record from scratch sixty times a second.
    QCOMPARE(reset.count(), 0);
    QVERIFY2(changed.count() >= 20, qPrintable(QString::number(changed.count())));

    // A different scene is a different scene.
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kCircleType)).isEmpty());
    model.setDocument(scene);

    QCOMPARE(rows->rowCount(), 2);
    QCOMPARE(reset.count(), 1);
}

void TestStyleModel::turnsARecordWhileSomethingIsPlaying() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kRecordType));
    QVERIFY(!id.isEmpty());

    StyleModel model;
    model.setDocument(scene);

    // Nothing is playing, so nothing turns, and there is no clock for it.
    QVERIFY(!model.isMoving());

    model.setPlaying(true);
    QVERIFY(model.isMoving());

    for (int frame = 0; frame < 120; ++frame) {
        model.advance(16);
    }

    QVariantMap record;
    for (const QVariant& entry : model.elements()) {
        const QVariantMap element = entry.toMap();
        if (element.value(QStringLiteral("type")).toString() ==
            QString::fromUtf8(lw::style::kRecordType)) {
            record = element;
        }
    }

    // Where it has turned to and how fast it is going, which is what the
    // drawing needs. Nothing about the music: no source was ever set.
    QVERIFY2(record.value(QStringLiteral("angle")).toReal() > 0.0,
             qPrintable(QString::number(record.value(QStringLiteral("angle")).toReal())));
    QVERIFY(record.value(QStringLiteral("spin")).toReal() > 0.5);
}

void TestStyleModel::letsARecordRunDownRatherThanStoppingIt() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kRecordType)).isEmpty());

    StyleModel model;
    model.setDocument(scene);
    model.setPlaying(true);

    for (int frame = 0; frame < 200; ++frame) {
        model.advance(16);
    }

    model.setPlaying(false);

    // Still moving: a record that stopped dead when the song was paused
    // would be a picture being switched off.
    QVERIFY(model.isMoving());

    int frames = 0;
    while (model.isMoving() && frames < 2000) {
        model.advance(16);
        ++frames;
    }

    QVERIFY2(!model.isMoving(), "the record never came to a stop");
    QVERIFY2(frames > 20, qPrintable(QString::number(frames)));
}

void TestStyleModel::offersTheTwoLayersTheViewDrawsOnTheirOwn() {
    const StyleModel model;

    QCOMPARE(model.lyrics(), model.layers().value(kLyrics).toMap());
    QCOMPARE(model.background(), model.layers().value(kBackground).toMap());
}

void TestStyleModel::saysWhetherALayerIsOn() {
    StyleModel model;
    QVERIFY(model.background().value(QStringLiteral("enabled")).toBool());

    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setLayerEnabled(kBackground, false));
    model.setDocument(document);

    // Offered alongside the properties, so the QML can ask whether to draw a
    // layer without a second lookup.
    QVERIFY(!model.background().value(QStringLiteral("enabled")).toBool());
}

void TestStyleModel::coloursArriveAsColours() {
    const StyleModel model;

    // QML needs a colour, not the text a document holds it as.
    const QVariant active = model.lyrics().value(QStringLiteral("activeColor"));
    QCOMPARE(active.typeId(), QMetaType::QColor);
    QCOMPARE(active.value<QColor>(), QColor(0xff, 0xff, 0xff));
}

void TestStyleModel::reportsOneChangeForAWholeDocument() {
    StyleModel model;
    QSignalSpy spy(&model, &StyleModel::changed);
    QVERIFY(spy.isValid());

    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesAbove"), 1));
    model.setDocument(document);

    // A style changes all at once or not at all, so the view relays out once
    // rather than once per setting.
    QCOMPARE(spy.count(), 1);
    QCOMPARE(model.lyrics().value(QStringLiteral("fontSizePx")).toInt(), 34);
}

void TestStyleModel::saysNothingWhenTheDocumentIsUnchanged() {
    StyleModel model;
    QSignalSpy spy(&model, &StyleModel::changed);
    QVERIFY(spy.isValid());

    model.setDocument(StyleDocument::defaults());
    model.resetToDefaults();

    // The document arrives again every time the application has anything to
    // say about the style. Relaying out for a document that says the same
    // thing would be work nobody asked for.
    QCOMPARE(spy.count(), 0);
}

void TestStyleModel::readsADocumentThatArrivedAsData() {
    StyleModel model;

    StyleDocument document = StyleDocument::defaults();
    document.setName(QStringLiteral("Placeholder"));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 52));

    // This is how a style reaches a view running in the desktop shell: as the
    // data it already is, down the same stream as the lyrics.
    model.setFromJson(document.toJson());

    QCOMPARE(model.name(), QStringLiteral("Placeholder"));
    QCOMPARE(model.lyrics().value(QStringLiteral("fontSizePx")).toInt(), 52);
}

void TestStyleModel::readsAThemeFromBeforeTheDocument() {
    StyleModel model;
    model.setFromJson(jsonFrom(R"({"name": "Old", "font": {"sizePx": 44}})"));

    QCOMPARE(model.name(), QStringLiteral("Old"));
    QCOMPARE(model.lyrics().value(QStringLiteral("fontSizePx")).toInt(), 44);
}

void TestStyleModel::goesBackToTheDefaultsForNothingAtAll() {
    StyleModel model;

    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 52));
    model.setDocument(document);

    // Nothing at all is what a view sees before the application has said
    // anything, and the defaults are the right thing to draw then.
    model.setFromJson(QJsonObject{});
    QCOMPARE(model.lyrics().value(QStringLiteral("fontSizePx")).toInt(), 48);
}

void TestStyleModel::readsOneValueOnItsOwn() {
    const StyleModel model;

    QCOMPARE(model.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);
    QVERIFY(!model.value(kLyrics, QStringLiteral("fontSizeInches")).isValid());
}

void TestStyleModel::offersTheSceneInTheOrderItIsDrawn() {
    StyleDocument scene = StyleDocument::defaults();
    const QString circle = scene.addElement(QString::fromUtf8(lw::style::kCircleType));
    const QString ring = scene.addElement(QString::fromUtf8(lw::style::kRingType));

    StyleModel model;
    model.setDocument(scene);

    const QVariantList drawn = model.elements();

    // The backdrop and the words are drawn by the view itself; everything
    // else is the scene, in the order it was put there.
    QCOMPARE(drawn.size(), 2);
    QCOMPARE(drawn.at(0).toMap().value(QStringLiteral("id")).toString(), circle);
    QCOMPARE(drawn.at(1).toMap().value(QStringLiteral("id")).toString(), ring);
    QCOMPARE(drawn.at(0).toMap().value(QStringLiteral("type")).toString(),
             QString::fromUtf8(lw::style::kCircleType));
}

void TestStyleModel::saysWhichSideOfTheWordsEachElementIsOn() {
    StyleDocument scene = StyleDocument::defaults();
    const QString behind = scene.addElement(QString::fromUtf8(lw::style::kCircleType));
    const QString inFront = scene.addElement(QString::fromUtf8(lw::style::kRingType));

    // Behind until asked otherwise, whatever order they were added in.
    StyleModel model;
    model.setDocument(scene);
    QCOMPARE(model.sceneStacking(), QStringLiteral("back"));
    QVERIFY(scene.setValue(inFront, QStringLiteral("stacking"), QStringLiteral("front")));

    model.setDocument(scene);

    const QVariantList drawn = model.elements();
    QCOMPARE(drawn.size(), 2);

    for (const QVariant& entry : drawn) {
        const QVariantMap element = entry.toMap();
        const bool expected = element.value(QStringLiteral("id")).toString() == behind;

        QCOMPARE(element.value(QStringLiteral("behindTheWords")).toBool(), expected);
    }

    QVERIFY(!inFront.isEmpty());
    QCOMPARE(model.sceneStacking(), QStringLiteral("front"));
    QVERIFY(StyleModel().sceneStacking().isEmpty());
}

void TestStyleModel::offersWhatSitsSomewhereToBeDragged() {
    const auto placesOf = [](const char* type, const QString& features = {}) {
        StyleDocument scene = StyleDocument::defaults();
        const QString id = scene.addElement(QString::fromUtf8(type));
        if (!features.isEmpty()) {
            scene.setValue(id, QStringLiteral("features"), features);
        }
        StyleModel model;
        model.setDocument(scene);
        return model.places();
    };

    for (const char* type : {lw::style::kPixelHeartType, lw::style::kRecordType, lw::style::kSpectrumDeviceType,
                             lw::style::kSpectrumType, lw::style::kStringsType, lw::style::kInkType}) {
        QCOMPARE(placesOf(type).size(), 1);
    }
    QCOMPARE(placesOf(lw::style::kShadertoyType, QStringLiteral("speed,box")).size(), 1);

    // One that runs the whole way across goes up and down only.
    const QVariantMap band = placesOf(lw::style::kShadertoyType, QStringLiteral("colour,across")).first().toMap();
    QVERIFY(band.value(QStringLiteral("keyX")).toString().isEmpty());
    QCOMPARE(band.value(QStringLiteral("acrossOfWidth")).toReal(), 1.0);
    QVERIFY(!band.value(QStringLiteral("stands")).toBool());

    // One that covers the screen has nowhere to go.
    QVERIFY(placesOf(lw::style::kShadertoyType, QStringLiteral("speed")).isEmpty());

    // And a row the width of the screen only goes up and down.
    QVERIFY(placesOf(lw::style::kStringsType).first().toMap().value(QStringLiteral("keyX")).toString().isEmpty());
}

void TestStyleModel::wavesAPathAsTheSceneGoesOn() {
    StyleDocument scene = StyleDocument::defaults();
    const QString path = scene.addElement(QString::fromUtf8(lw::style::kPathType));

    QVERIFY(scene.setValue(path,
                           QStringLiteral("points"),
                           QStringLiteral("0.0,0.5 0.25,0.5 0.5,0.5 0.75,0.5 1.0,0.5")));
    QVERIFY(scene.setValue(path, QStringLiteral("wobble"), 0.2));
    QVERIFY(scene.setValue(path, QStringLiteral("wobbleSpeed"), 2.0));

    StyleModel model;
    model.setDocument(scene);

    const auto pointsOf = [&model]() {
        return model.elements().first().toMap().value(QStringLiteral("drawnPoints")).toList();
    };

    const QVariantList before = pointsOf();
    QCOMPARE(before.size(), 5);

    // Half a second later the wave has travelled, so the middle of the
    // line is somewhere else and both ends are exactly where they were.
    model.advance(500);
    const QVariantList after = pointsOf();

    QVERIFY(before.at(2).toPointF() != after.at(2).toPointF());
    QCOMPARE(before.first().toPointF(), after.first().toPointF());
    QCOMPARE(before.last().toPointF(), after.last().toPointF());
}

void TestStyleModel::standsStillWithNothingBoundToTheMusic() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kCircleType)).isEmpty());

    StyleModel model;
    model.setDocument(scene);

    // A scene with no reactions in it costs nothing: no clock, no frames,
    // and nothing for the machine to do between songs.
    QVERIFY(!model.isReacting());
    QVERIFY(!model.isMoving());
}

QTEST_GUILESS_MAIN(TestStyleModel)

#include "tst_style_model.moc"
