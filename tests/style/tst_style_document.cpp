#include "style/property_schema.h"
#include "style/style_document.h"

#include <QColor>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QVariantMap>

using lw::style::kBackgroundLayerId;
using lw::style::kLyricsLayerId;
using lw::style::schemaVersionOf;
using lw::style::StyleDocument;
using lw::style::styleSchema;

namespace {

const QString kLyrics = QStringLiteral("lyrics");
const QString kBackground = QStringLiteral("background");

[[nodiscard]] QJsonObject jsonFrom(const QByteArray& text) {
    return QJsonDocument::fromJson(text).object();
}

// True when any problem mentions the given words, so a test can say what it
// expected to be complained about without matching a whole sentence.
[[nodiscard]] bool mentions(const QStringList& problems, const QString& words) {
    for (const QString& problem : problems) {
        if (problem.contains(words)) {
            return true;
        }
    }
    return false;
}

}  // namespace

class TestStyleDocument : public QObject {
    Q_OBJECT

private slots:
    void startsWithTheTwoElementsEverySceneHas();
    void startsWithEveryPropertyAtItsDefault();

    void readsAndWritesOneProperty();
    void refusesAPropertyTheLayerDoesNotHave();
    void refusesALayerThatIsNotThere();
    void refusesAValueItCannotRead();
    void keepsAValueInsideItsRange();
    void holdsNothingForAValueEqualToTheDefault();
    void saysNothingChangedWhenTheValueIsAlreadyThere();

    void putsOnePropertyBack();
    void putsAWholeLayerBack();
    void saysWhetherAPropertyIsStillTheDefault();
    void turnsALayerOffAndOnAgain();

    void survivesARoundTrip();
    void writesOnlyWhatDiffersFromTheDefaults();
    void saysWhichVersionWroteIt();

    void inheritsWhateverTheFileDoesNotMention();
    void addsLayersTheFileLeftOut();
    void keepsTheOrderTheFileListsLayersIn();
    void dropsALayerTypeNobodyDeclared();
    void dropsAPropertyNobodyDeclared();
    void bringsANumberOutsideItsRangeBackIn();
    void leavesAValueOfTheWrongTypeAtItsDefault();
    void drawsAnOrbWhoseLookIsGoneAsGlass();
    void saysWhenANewerVersionWroteIt();
    void dropsASecondLayerWithTheSameName();
    void dropsALayerWhoseShaderIsGone();
    void survivesRubbish_data();
    void survivesRubbish();

    void comparesByWhatItHolds();
};

void TestStyleDocument::startsWithTheTwoElementsEverySceneHas() {
    const StyleDocument document = StyleDocument::defaults();

    // The backdrop and the words, and nothing else: a scene that started
    // with one of every kind would be a scene nobody asked for.
    QCOMPARE(document.layers().size(), 2);
    QVERIFY(document.hasLayer(QString::fromUtf8(kBackgroundLayerId)));
    QVERIFY(document.hasLayer(QString::fromUtf8(kLyricsLayerId)));

    // The background is drawn first, so it is listed first.
    QCOMPARE(document.layerIds().first(), QString::fromUtf8(kBackgroundLayerId));
}

void TestStyleDocument::startsWithEveryPropertyAtItsDefault() {
    const StyleDocument document = StyleDocument::defaults();
    const QVariantMap resolved = document.resolved(kLyrics);

    QCOMPARE(resolved.value(QStringLiteral("fontSizePx")).toInt(), 48);
    QCOMPARE(resolved.value(QStringLiteral("anchor")).toString(), QStringLiteral("center"));
    QCOMPARE(resolved.value(QStringLiteral("activeColor")).value<QColor>(),
             QColor(0xff, 0xff, 0xff));
    QCOMPARE(document.resolved(kBackground).value(QStringLiteral("dimOpacity")).toDouble(), 0.0);
}

void TestStyleDocument::readsAndWritesOneProperty() {
    StyleDocument document = StyleDocument::defaults();

    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 34);
    QCOMPARE(document.resolved(kLyrics).value(QStringLiteral("fontSizePx")).toInt(), 34);
}

void TestStyleDocument::refusesAPropertyTheLayerDoesNotHave() {
    StyleDocument document = StyleDocument::defaults();

    // The schema is the whole list of what a layer has. Anything else would
    // be written to a file nothing ever reads back.
    QVERIFY(!document.setValue(kLyrics, QStringLiteral("fontSizeInches"), 3));
    QVERIFY(!document.value(kLyrics, QStringLiteral("fontSizeInches")).isValid());
}

void TestStyleDocument::refusesALayerThatIsNotThere() {
    StyleDocument document = StyleDocument::defaults();

    QVERIFY(!document.setValue(QStringLiteral("glitter"), QStringLiteral("fontSizePx"), 34));
    QVERIFY(!document.value(QStringLiteral("glitter"), QStringLiteral("fontSizePx")).isValid());
    QVERIFY(document.resolved(QStringLiteral("glitter")).isEmpty());
}

void TestStyleDocument::refusesAValueItCannotRead() {
    StyleDocument document = StyleDocument::defaults();

    QVERIFY(!document.setValue(kLyrics, QStringLiteral("fontSizePx"), QStringLiteral("big")));
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);
}

void TestStyleDocument::keepsAValueInsideItsRange() {
    StyleDocument document = StyleDocument::defaults();

    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 100000));
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 400);
}

void TestStyleDocument::holdsNothingForAValueEqualToTheDefault() {
    StyleDocument document = StyleDocument::defaults();

    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 48));

    // Set back to how it started, the document is back to how it started.
    // That is what keeps a file from growing every time a slider is dragged
    // and let go, and what lets a saved theme say only what it changed.
    QVERIFY(document.isDefault(kLyrics, QStringLiteral("fontSizePx")));
    QCOMPARE(document, StyleDocument::defaults());
}

void TestStyleDocument::saysNothingChangedWhenTheValueIsAlreadyThere() {
    StyleDocument document = StyleDocument::defaults();

    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));

    // The editor's undo history is a stack of documents, so a set that
    // changes nothing must not become a step to undo.
    QVERIFY(!document.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
}

void TestStyleDocument::putsOnePropertyBack() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesAbove"), 1));

    QVERIFY(document.resetValue(kLyrics, QStringLiteral("fontSizePx")));
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);
    QCOMPARE(document.value(kLyrics, QStringLiteral("linesAbove")).toInt(), 1);

    QVERIFY(!document.resetValue(kLyrics, QStringLiteral("fontSizePx")));
}

void TestStyleDocument::putsAWholeLayerBack() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
    QVERIFY(document.setLayerEnabled(kLyrics, false));

    QVERIFY(document.resetLayer(kLyrics));
    QCOMPARE(document.resolved(kLyrics), StyleDocument::defaults().resolved(kLyrics));
    QVERIFY(document.isLayerEnabled(kLyrics));

    QVERIFY(!document.resetLayer(kLyrics));
}

void TestStyleDocument::saysWhetherAPropertyIsStillTheDefault() {
    StyleDocument document = StyleDocument::defaults();

    QVERIFY(document.isDefault(kLyrics, QStringLiteral("fontSizePx")));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
    QVERIFY(!document.isDefault(kLyrics, QStringLiteral("fontSizePx")));
}

void TestStyleDocument::turnsALayerOffAndOnAgain() {
    StyleDocument document = StyleDocument::defaults();

    QVERIFY(document.isLayerEnabled(kBackground));
    QVERIFY(document.setLayerEnabled(kBackground, false));
    QVERIFY(!document.isLayerEnabled(kBackground));
    QVERIFY(!document.setLayerEnabled(kBackground, false));

    QVERIFY(!document.isLayerEnabled(QStringLiteral("glitter")));
}

void TestStyleDocument::survivesARoundTrip() {
    StyleDocument original = StyleDocument::defaults();
    original.setName(QStringLiteral("Placeholder"));
    QVERIFY(original.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
    QVERIFY(original.setValue(kLyrics, QStringLiteral("anchor"), QStringLiteral("bottomRight")));
    QVERIFY(original.setValue(kLyrics, QStringLiteral("activeColor"), QStringLiteral("#ff0000")));
    QVERIFY(original.setValue(kLyrics, QStringLiteral("inactiveScale"), 0.7));
    QVERIFY(original.setValue(kBackground, QStringLiteral("dimOpacity"), 0.9));
    QVERIFY(original.setLayerEnabled(kBackground, false));

    const StyleDocument restored = StyleDocument::fromJson(original.toJson());

    QCOMPARE(restored, original);
    QCOMPARE(restored.name(), QStringLiteral("Placeholder"));
    QCOMPARE(restored.value(kLyrics, QStringLiteral("activeColor")).value<QColor>(),
             QColor(0xff, 0, 0));
    QVERIFY(!restored.isLayerEnabled(kBackground));
}

void TestStyleDocument::writesOnlyWhatDiffersFromTheDefaults() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));

    const QJsonArray layers = document.toJson().value(QStringLiteral("layers")).toArray();
    QCOMPARE(layers.size(), 2);

    for (const QJsonValue& entry : layers) {
        const QJsonObject layer = entry.toObject();
        const QJsonObject properties = layer.value(QStringLiteral("properties")).toObject();

        if (layer.value(QStringLiteral("id")).toString() == kLyrics) {
            // One property set means one property written, so a saved theme
            // reads as a list of decisions rather than of every number.
            QCOMPARE(properties.size(), 1);
            QCOMPARE(properties.value(QStringLiteral("fontSizePx")).toInt(), 34);
        } else {
            QVERIFY(properties.isEmpty());
        }
    }
}

void TestStyleDocument::saysWhichVersionWroteIt() {
    QCOMPARE(StyleDocument::defaults().toJson().value(QStringLiteral("schemaVersion")).toInt(),
             StyleDocument::kSchemaVersion);
    QCOMPARE(schemaVersionOf(StyleDocument::defaults().toJson()), StyleDocument::kSchemaVersion);

    // Nothing to say is zero, which is how a file that predates the version
    // is told apart from one written at version one.
    QCOMPARE(schemaVersionOf(QJsonObject{}), 0);
}

void TestStyleDocument::inheritsWhateverTheFileDoesNotMention() {
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "name": "Minimal",
        "layers": [{"id": "lyrics", "type": "lyrics",
                    "properties": {"fontSizePx": 60}}]
    })"));

    // A document may change one property and say nothing else, which is what
    // makes writing a theme by hand approachable.
    QCOMPARE(document.name(), QStringLiteral("Minimal"));
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 60);
    QCOMPARE(document.value(kLyrics, QStringLiteral("linesAbove")).toInt(), 3);
    QCOMPARE(document.value(kLyrics, QStringLiteral("anchor")).toString(),
             QStringLiteral("center"));
}

void TestStyleDocument::addsLayersTheFileLeftOut() {
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "layers": [{"id": "lyrics", "type": "lyrics", "properties": {}}]
    })"));

    // The view asks for a layer by name. A file that forgot one must still
    // leave something to draw.
    QVERIFY(document.hasLayer(kBackground));
    QCOMPARE(document.resolved(kBackground).value(QStringLiteral("dimOpacity")).toDouble(), 0.0);
}

void TestStyleDocument::keepsTheOrderTheFileListsLayersIn() {
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "layers": [{"id": "lyrics", "type": "lyrics", "properties": {}},
                   {"id": "background", "type": "background", "properties": {}}]
    })"));

    // The order layers are listed in is the order they are drawn in, so it
    // belongs to the file rather than to the schema.
    QCOMPARE(document.layerIds(), QStringList({kLyrics, kBackground}));
}

void TestStyleDocument::dropsALayerTypeNobodyDeclared() {
    QStringList problems;
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "layers": [{"id": "sparkle", "type": "sparkle", "properties": {"amount": 3}},
                   {"id": "lyrics", "type": "lyrics", "properties": {}}]
    })"),
                                                           &problems);

    // A document written by a newer build may hold a layer this one cannot
    // draw. Dropping it is right; doing it quietly is not.
    QVERIFY(!document.hasLayer(QStringLiteral("sparkle")));
    QVERIFY2(mentions(problems, QStringLiteral("sparkle")),
             qPrintable(problems.join(QStringLiteral("; "))));
}

void TestStyleDocument::dropsAPropertyNobodyDeclared() {
    QStringList problems;
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "layers": [{"id": "lyrics", "type": "lyrics",
                    "properties": {"fontSizePx": 40, "fontSizeInches": 3}}]
    })"),
                                                           &problems);

    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 40);
    QVERIFY(!document.value(kLyrics, QStringLiteral("fontSizeInches")).isValid());
    QVERIFY2(mentions(problems, QStringLiteral("fontSizeInches")),
             qPrintable(problems.join(QStringLiteral("; "))));
}

void TestStyleDocument::bringsANumberOutsideItsRangeBackIn() {
    QStringList problems;
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "layers": [{"id": "lyrics", "type": "lyrics",
                    "properties": {"fontSizePx": 100000, "offsetY": -40.0}}]
    })"),
                                                           &problems);

    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 400);
    QCOMPARE(document.value(kLyrics, QStringLiteral("offsetY")).toDouble(), -2.0);
    QVERIFY2(mentions(problems, QStringLiteral("fontSizePx")),
             qPrintable(problems.join(QStringLiteral("; "))));
}

// Four looks the orb had have been taken away. A document that still asks
// for one is an orb all the same, in the look it comes with.
void TestStyleDocument::drawsAnOrbWhoseLookIsGoneAsGlass() {
    for (const char* look : {"halo", "aura", "liquid", "pearl"}) {
        const QJsonObject orb{{QStringLiteral("id"), QStringLiteral("orb")},
                              {QStringLiteral("type"), QStringLiteral("shadertoy")},
                              {QStringLiteral("properties"),
                               QJsonObject{{QStringLiteral("features"), QStringLiteral("orb,speed,box")},
                                           {QStringLiteral("size"), 0.4},
                                           {QStringLiteral("look"), QString::fromUtf8(look)}}}};
        const StyleDocument document = StyleDocument::fromJson(
            QJsonObject{{QStringLiteral("schemaVersion"), 1}, {QStringLiteral("layers"), QJsonArray{orb}}});
        QCOMPARE(document.value(QStringLiteral("orb"), QStringLiteral("look")).toString(),
                 QStringLiteral("glass"));
        QCOMPARE(document.value(QStringLiteral("orb"), QStringLiteral("size")).toDouble(), 0.4);
    }
}

void TestStyleDocument::leavesAValueOfTheWrongTypeAtItsDefault() {
    QStringList problems;
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "layers": [{"id": "lyrics", "type": "lyrics",
                    "properties": {"fontSizePx": "big", "anchor": 3,
                                   "activeColor": "not a colour"}}]
    })"),
                                                           &problems);

    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);
    QCOMPARE(document.value(kLyrics, QStringLiteral("anchor")).toString(),
             QStringLiteral("center"));
    QCOMPARE(document.value(kLyrics, QStringLiteral("activeColor")).value<QColor>(),
             QColor(0xff, 0xff, 0xff));
    QCOMPARE(problems.size(), 3);
}

void TestStyleDocument::saysWhenANewerVersionWroteIt() {
    QStringList problems;
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 99,
        "layers": [{"id": "lyrics", "type": "lyrics", "properties": {"fontSizePx": 40}}]
    })"),
                                                           &problems);

    // Read as far as it can be: a user who went back a version should still
    // see their lyrics. Whoever owns the file decides whether to write over
    // it, and needs to be told.
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 40);
    QVERIFY2(mentions(problems, QStringLiteral("newer version")),
             qPrintable(problems.join(QStringLiteral("; "))));
}

void TestStyleDocument::dropsASecondLayerWithTheSameName() {
    QStringList problems;
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "layers": [{"id": "lyrics", "type": "lyrics", "properties": {"fontSizePx": 40}},
                   {"id": "lyrics", "type": "lyrics", "properties": {"fontSizePx": 80}}]
    })"),
                                                           &problems);

    // A layer is asked for by name, so two with one name means one of them
    // can never be reached.
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 40);
    QVERIFY(!problems.isEmpty());
}

// A look saved with a theme that has since been taken out opens as a plain
// one, without a word: nothing is wrong with the file.
void TestStyleDocument::dropsALayerWhoseShaderIsGone() {
    const auto read = [](const char* name, const char* shader, QStringList* problems) {
        return StyleDocument::fromJson(
            jsonFrom(QStringLiteral(R"({"schemaVersion": 1, "name": "%1",
                "layers": [{"id": "background", "type": "background"},
                           {"id": "scene", "type": "shadertoy", "properties": {"shader": "%2"}},
                           {"id": "lyrics", "type": "lyrics", "properties": {"fontSizePx": 40}}]})")
                         .arg(QString::fromUtf8(name), QString::fromUtf8(shader))
                         .toUtf8()),
            problems);
    };

    for (const auto& [name, shader] : {std::pair{"Circular Equalizer", "builtin:equalizer"},
                                       std::pair{"Milkdrop Flow", "builtin:flow"},
                                       std::pair{"Deep Sea", "builtin:deep_sea"}}) {
        QStringList problems;
        const StyleDocument document = read(name, shader, &problems);
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(QLatin1Char('\n'))));
        QCOMPARE(document.layerIds(), StyleDocument::defaults().layerIds());
        QCOMPARE(document.name(), StyleDocument::defaults().name());
        QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 40);
    }

    // So does one made of a kind of layer there no longer is.
    QStringList problems;
    const StyleDocument vinyl = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1, "name": "Vinyl",
        "layers": [{"id": "record", "type": "record", "properties": {"size": 0.4}},
                   {"id": "lyrics", "type": "lyrics", "properties": {"fontSizePx": 40}}]
    })"),
                                                        &problems);
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join(QLatin1Char('\n'))));
    QCOMPARE(vinyl.name(), StyleDocument::defaults().name());
    QVERIFY(!vinyl.hasLayer(QStringLiteral("record")));

    // And a card there no longer is leaves the words with no card.
    const StyleDocument carded = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "layers": [{"id": "lyrics", "type": "lyrics", "properties": {"cardStyle": "holo"}}]
    })"));
    QCOMPARE(carded.value(kLyrics, QStringLiteral("cardStyle")).toString(), QStringLiteral("none"));

    // A theme of the user's own keeps its name, and any other shader stays.
    QCOMPARE(read("Mine", "builtin:flow", nullptr).name(), QStringLiteral("Mine"));
    QVERIFY(read("Mine", "builtin:silk", nullptr).hasLayer(QStringLiteral("scene")));
}

void TestStyleDocument::survivesRubbish_data() {
    QTest::addColumn<QByteArray>("json");

    QTest::newRow("empty") << QByteArray("{}");
    QTest::newRow("layers are not an array") << QByteArray(R"({"layers": 3})");
    QTest::newRow("a layer is not an object") << QByteArray(R"({"layers": [7, "lyrics"]})");
    QTest::newRow("a layer with no type") << QByteArray(R"({"layers": [{"id": "lyrics"}]})");
    QTest::newRow("properties are not an object")
        << QByteArray(R"({"layers": [{"id": "lyrics", "type": "lyrics", "properties": 4}]})");
    QTest::newRow("a name that is not text") << QByteArray(R"({"name": 42})");
}

void TestStyleDocument::survivesRubbish() {
    QFETCH(QByteArray, json);

    // A broken document leaves the view on its defaults rather than blank.
    const StyleDocument document = StyleDocument::fromJson(jsonFrom(json));

    QVERIFY(document.hasLayer(kLyrics));
    QVERIFY(document.hasLayer(kBackground));
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);
    QVERIFY(!document.name().isEmpty());
}

void TestStyleDocument::comparesByWhatItHolds() {
    StyleDocument one = StyleDocument::defaults();
    StyleDocument other = StyleDocument::defaults();

    QCOMPARE(one, other);

    QVERIFY(one.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
    QVERIFY(one != other);

    QVERIFY(other.setValue(kLyrics, QStringLiteral("fontSizePx"), 34));
    QCOMPARE(one, other);
}

QTEST_GUILESS_MAIN(TestStyleDocument)

#include "tst_style_document.moc"
