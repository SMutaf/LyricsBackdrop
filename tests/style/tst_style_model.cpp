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
    const StyleModel model;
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

    QCOMPARE(layers.size(), styleSchema().layers().size());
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

QTEST_GUILESS_MAIN(TestStyleModel)

#include "tst_style_model.moc"
