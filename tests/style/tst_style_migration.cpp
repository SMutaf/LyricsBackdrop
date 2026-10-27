#include "style/style_document.h"
#include "style/style_migration.h"

#include <QColor>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTest>

using lw::style::applyLegacyAppearance;
using lw::style::applyLegacyTheme;
using lw::style::looksLikeLegacyTheme;
using lw::style::readStyleOrLegacy;
using lw::style::StyleDocument;

namespace {

const QString kLyrics = QStringLiteral("lyrics");
const QString kBackground = QStringLiteral("background");

[[nodiscard]] QJsonObject jsonFrom(const QByteArray& text) {
    return QJsonDocument::fromJson(text).object();
}

// A theme file in the shape the application used before the style document.
// The values are invented, and deliberately none of them a default, so that
// a value that failed to be carried across shows up as the default rather
// than passing by accident.
[[nodiscard]] QJsonObject legacyTheme() {
    return jsonFrom(R"({
        "name": "Placeholder",
        "font": {"family": "Placeholder Sans", "sizePx": 48, "weight": 700},
        "colors": {"activeLine": "#ff0000", "inactiveLine": "#00ff00", "status": "#0000ff",
                   "scrim": "#101010", "shadow": "#202020"},
        "layout": {"horizontalAlignment": "left", "verticalAnchor": 0.3, "linesAbove": 1,
                   "linesBelow": 6, "lineSpacingPx": 20, "sideMarginPx": 10,
                   "maxWidthFraction": 0.4},
        "effects": {"animationDurationMs": 250, "fadeDurationMs": 900, "scrimOpacity": 0.9,
                    "inactiveOpacity": 0.2, "inactiveScale": 0.5, "pausedOpacity": 0.3,
                    "shadowOpacity": 0.1, "shadowOffsetPx": 5}
    })");
}

}  // namespace

class TestStyleMigration : public QObject {
    Q_OBJECT

private slots:
    void recognisesAThemeFileFromBeforeTheDocument();
    void doesNotTakeADocumentForAnOldThemeFile_data();
    void doesNotTakeADocumentForAnOldThemeFile();

    void carriesTheFontAcross();
    void carriesTheColoursAcross();
    void movesTheDimAreaOntoTheBackgroundLayer();
    void turnsOneAlignmentIntoTwoProperties();
    void turnsTheOldAnchorIntoANudgeFromTheMiddle();
    void carriesTheLayoutAcross();
    void carriesTheEffectsAcross();
    void leavesWhatTheThemeDidNotMentionAtItsDefault();
    void leavesAValueTheSchemaRefusesAtItsDefault();

    void carriesTheAppearanceSettingsAcross();
    void ignoresTheOldPlaceholdersForNotSet();
    void appliesTheAppearanceSettingsOverTheTheme();

    void readsEitherShape();
    void readsNothingAsTheDefaults();
};

void TestStyleMigration::recognisesAThemeFileFromBeforeTheDocument() {
    QVERIFY(looksLikeLegacyTheme(legacyTheme()));
    QVERIFY(looksLikeLegacyTheme(jsonFrom(R"({"colors": {"activeLine": "#ff0000"}})")));
}

void TestStyleMigration::doesNotTakeADocumentForAnOldThemeFile_data() {
    QTest::addColumn<QByteArray>("json");

    QTest::newRow("a document") << QByteArray(R"({"schemaVersion": 1, "layers": []})");
    QTest::newRow("a document with a layer called font")
        << QByteArray(R"({"layers": [{"id": "lyrics", "type": "lyrics"}], "font": {}})");
    QTest::newRow("empty") << QByteArray("{}");
    QTest::newRow("a name and nothing else") << QByteArray(R"({"name": "Placeholder"})");
}

void TestStyleMigration::doesNotTakeADocumentForAnOldThemeFile() {
    QFETCH(QByteArray, json);

    // Having layers is what settles it: a document says so even when it
    // happens to carry a word the old shape used.
    QVERIFY(!looksLikeLegacyTheme(jsonFrom(json)));
}

void TestStyleMigration::carriesTheFontAcross() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, legacyTheme());

    QCOMPARE(document.name(), QStringLiteral("Placeholder"));
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontFamily")).toString(),
             QStringLiteral("Placeholder Sans"));
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontWeight")).toInt(), 700);
}

void TestStyleMigration::carriesTheColoursAcross() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, legacyTheme());

    QCOMPARE(document.value(kLyrics, QStringLiteral("activeColor")).value<QColor>(),
             QColor(0xff, 0, 0));
    QCOMPARE(document.value(kLyrics, QStringLiteral("inactiveColor")).value<QColor>(),
             QColor(0, 0xff, 0));
    QCOMPARE(document.value(kLyrics, QStringLiteral("statusColor")).value<QColor>(),
             QColor(0, 0, 0xff));
    QCOMPARE(document.value(kLyrics, QStringLiteral("shadowColor")).value<QColor>(),
             QColor(0x20, 0x20, 0x20));
}

void TestStyleMigration::movesTheDimAreaOntoTheBackgroundLayer() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, legacyTheme());

    // The old theme kept the dim area among the lyrics settings. It is a
    // layer of its own now, and a user's choice of it has to survive that.
    QCOMPARE(document.value(kBackground, QStringLiteral("dimColor")).value<QColor>(),
             QColor(0x10, 0x10, 0x10));
    QCOMPARE(document.value(kBackground, QStringLiteral("dimOpacity")).toDouble(), 0.9);
}

void TestStyleMigration::turnsOneAlignmentIntoTwoProperties() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, legacyTheme());

    // The old word said both where the column of words sat and how the words
    // lined up inside it. Those are separate now, and both meant "left".
    QCOMPARE(document.value(kLyrics, QStringLiteral("anchor")).toString(), QStringLiteral("left"));
    QCOMPARE(document.value(kLyrics, QStringLiteral("textAlignment")).toString(),
             QStringLiteral("left"));
}

void TestStyleMigration::turnsTheOldAnchorIntoANudgeFromTheMiddle() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, legacyTheme());

    // The old anchor was where the current line sat as a fraction of the
    // height; 0.3 is a fifth of the screen above the middle.
    QCOMPARE(document.value(kLyrics, QStringLiteral("offsetY")).toDouble(), -0.2);
}

void TestStyleMigration::carriesTheLayoutAcross() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, legacyTheme());

    QCOMPARE(document.value(kLyrics, QStringLiteral("linesAbove")).toInt(), 1);
    QCOMPARE(document.value(kLyrics, QStringLiteral("linesBelow")).toInt(), 6);
    QCOMPARE(document.value(kLyrics, QStringLiteral("lineSpacingPx")).toInt(), 20);
    QCOMPARE(document.value(kLyrics, QStringLiteral("marginPx")).toInt(), 10);
    QCOMPARE(document.value(kLyrics, QStringLiteral("widthFraction")).toDouble(), 0.4);
}

void TestStyleMigration::carriesTheEffectsAcross() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, legacyTheme());

    QCOMPARE(document.value(kLyrics, QStringLiteral("durationMs")).toInt(), 250);
    QCOMPARE(document.value(kLyrics, QStringLiteral("fadeDurationMs")).toInt(), 900);
    QCOMPARE(document.value(kLyrics, QStringLiteral("inactiveOpacity")).toDouble(), 0.2);
    QCOMPARE(document.value(kLyrics, QStringLiteral("inactiveScale")).toDouble(), 0.5);
    QCOMPARE(document.value(kLyrics, QStringLiteral("pausedOpacity")).toDouble(), 0.3);
    QCOMPARE(document.value(kLyrics, QStringLiteral("shadowOpacity")).toDouble(), 0.1);
    QCOMPARE(document.value(kLyrics, QStringLiteral("shadowOffsetPx")).toInt(), 5);
}

void TestStyleMigration::leavesWhatTheThemeDidNotMentionAtItsDefault() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, jsonFrom(R"({"colors": {"activeLine": "#ff0000"}})"));

    QCOMPARE(document.value(kLyrics, QStringLiteral("activeColor")).value<QColor>(),
             QColor(0xff, 0, 0));
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 34);

    // The old shape had nothing to say about any of these, so they arrive at
    // the defaults rather than at nothing.
    QCOMPARE(document.value(kLyrics, QStringLiteral("edgeFadePx")).toInt(), 48);
    QCOMPARE(document.value(kLyrics, QStringLiteral("activeScale")).toDouble(), 1.0);
    QCOMPARE(document.value(kLyrics, QStringLiteral("safeAreaLeftPx")).toInt(), 0);
}

void TestStyleMigration::leavesAValueTheSchemaRefusesAtItsDefault() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, jsonFrom(R"({"font": {"sizePx": "big"},
                                  "layout": {"horizontalAlignment": "diagonal"},
                                  "colors": {"activeLine": "not a colour"}})"));

    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 34);
    QCOMPARE(document.value(kLyrics, QStringLiteral("anchor")).toString(),
             QStringLiteral("center"));
    QCOMPARE(document.value(kLyrics, QStringLiteral("activeColor")).value<QColor>(),
             QColor(0xff, 0xff, 0xff));
}

void TestStyleMigration::carriesTheAppearanceSettingsAcross() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyAppearance(document, jsonFrom(R"({"theme": "placeholder", "fontSizePx": 60,
                                                 "horizontalAlignment": "right",
                                                 "linesAbove": 2, "linesBelow": 0})"));

    // Somebody who had made their lyrics bigger and moved them right finds
    // them that way after the move, rather than back at the defaults.
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 60);
    QCOMPARE(document.value(kLyrics, QStringLiteral("anchor")).toString(), QStringLiteral("right"));
    QCOMPARE(document.value(kLyrics, QStringLiteral("textAlignment")).toString(),
             QStringLiteral("right"));
    QCOMPARE(document.value(kLyrics, QStringLiteral("linesAbove")).toInt(), 2);
    QCOMPARE(document.value(kLyrics, QStringLiteral("linesBelow")).toInt(), 0);
}

void TestStyleMigration::ignoresTheOldPlaceholdersForNotSet() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyAppearance(document, jsonFrom(R"({"fontSizePx": 0, "horizontalAlignment": "",
                                                 "linesAbove": -1, "linesBelow": -1})"));

    // In that file a size of zero and a line count of -1 both meant
    // "whatever the theme says", so neither is a value to apply.
    QCOMPARE(document, StyleDocument::defaults());
}

void TestStyleMigration::appliesTheAppearanceSettingsOverTheTheme() {
    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, legacyTheme());
    applyLegacyAppearance(document, jsonFrom(R"({"fontSizePx": 60})"));

    // The adjustments were merged over the theme, in that order, and the
    // order has to hold: the user set the size last and meant it.
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 60);
    QCOMPARE(document.value(kLyrics, QStringLiteral("fontWeight")).toInt(), 700);
}

void TestStyleMigration::readsEitherShape() {
    const StyleDocument fromLegacy = readStyleOrLegacy(legacyTheme());
    QCOMPARE(fromLegacy.value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);

    StyleDocument written = StyleDocument::defaults();
    QVERIFY(written.setValue(kLyrics, QStringLiteral("fontSizePx"), 22));
    QCOMPARE(readStyleOrLegacy(written.toJson()), written);
}

void TestStyleMigration::readsNothingAsTheDefaults() {
    QCOMPARE(readStyleOrLegacy(QJsonObject{}), StyleDocument::defaults());
}

QTEST_GUILESS_MAIN(TestStyleMigration)

#include "tst_style_migration.moc"
