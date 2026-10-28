#include "style/property_schema.h"
#include "style/style_document.h"
#include "style/style_model.h"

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
    void wavesAPathAsTheSceneGoesOn();
    void standsStillWithNothingBoundToTheMusic();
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
    QCOMPARE(model.lyrics().value(QStringLiteral("fontSizePx")).toInt(), 34);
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
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 48));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesAbove"), 1));
    model.setDocument(document);

    // A style changes all at once or not at all, so the view relays out once
    // rather than once per setting.
    QCOMPARE(spy.count(), 1);
    QCOMPARE(model.lyrics().value(QStringLiteral("fontSizePx")).toInt(), 48);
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
    QCOMPARE(model.lyrics().value(QStringLiteral("fontSizePx")).toInt(), 34);
}

void TestStyleModel::readsOneValueOnItsOwn() {
    const StyleModel model;

    QCOMPARE(model.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 34);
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
    QVERIFY(scene.moveElement(behind, 0));

    const QString inFront = scene.addElement(QString::fromUtf8(lw::style::kRingType));

    StyleModel model;
    model.setDocument(scene);

    const QVariantList drawn = model.elements();
    QCOMPARE(drawn.size(), 2);

    for (const QVariant& entry : drawn) {
        const QVariantMap element = entry.toMap();
        const bool expected = element.value(QStringLiteral("id")).toString() == behind;

        QCOMPARE(element.value(QStringLiteral("behindTheWords")).toBool(), expected);
    }

    QVERIFY(!inFront.isEmpty());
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
