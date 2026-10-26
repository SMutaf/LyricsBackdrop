#include "view/theme.h"
#include "view/theme_loader.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using lw::view::Theme;
using lw::view::ThemeLoader;

namespace {

QJsonObject jsonFrom(const QByteArray& text) {
    return QJsonDocument::fromJson(text).object();
}

bool writeFile(const QString& path, const QByteArray& contents) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    return file.write(contents) == contents.size();
}

}  // namespace

class TestTheme : public QObject {
    Q_OBJECT

private slots:
    void startsOnTheDefaults();
    void readsAWholeTheme();
    void inheritsWhateverAThemeDoesNotMention();
    void ignoresAnUnreadableColour();
    void ignoresAnUnknownAlignment();
    void clampsValuesOutOfRange_data();
    void clampsValuesOutOfRange();
    void survivesAnEmptyOrWrongShapedObject();
    void survivesAThemeOfTheWrongTypes();
    void reportsEveryChange();
    void survivesARoundTrip();

    void findsTheCompiledInTheme();
    void prefersAThemeEarlierInTheSearchPath();
    void listsEachNameOnce();
    void readsAThemeFromAPath();
    void returnsNothingForAMissingTheme();
    void returnsNothingForABrokenFile();
};

void TestTheme::startsOnTheDefaults() {
    const Theme theme;

    QCOMPARE(theme.property("name").toString(), QStringLiteral("Default"));
    QCOMPARE(theme.property("fontSizePx").toInt(), 34);
    QCOMPARE(theme.property("horizontalAlignment").toString(), QStringLiteral("center"));
    QCOMPARE(theme.property("verticalAnchor").toDouble(), 0.5);
    QCOMPARE(theme.property("animationDurationMs").toInt(), 400);
    QCOMPARE(theme.property("activeLineColor").value<QColor>(), QColor(0xff, 0xff, 0xff));
}

void TestTheme::readsAWholeTheme() {
    Theme theme;
    theme.setFromJson(jsonFrom(R"({
        "name": "Placeholder",
        "font": {"family": "Placeholder Sans", "sizePx": 48, "weight": 700},
        "colors": {"activeLine": "#ff0000", "inactiveLine": "#00ff00", "scrim": "#0000ff"},
        "layout": {"horizontalAlignment": "left", "verticalAnchor": 0.3, "linesAbove": 1,
                   "linesBelow": 6, "lineSpacingPx": 20, "sideMarginPx": 10,
                   "maxWidthFraction": 0.4},
        "effects": {"animationDurationMs": 250, "fadeDurationMs": 900, "scrimOpacity": 0.9,
                    "inactiveOpacity": 0.2, "inactiveScale": 0.5, "pausedOpacity": 0.3,
                    "shadowOpacity": 0.1, "shadowOffsetPx": 5}
    })"));

    QCOMPARE(theme.property("name").toString(), QStringLiteral("Placeholder"));
    QCOMPARE(theme.property("fontFamily").toString(), QStringLiteral("Placeholder Sans"));
    QCOMPARE(theme.property("fontSizePx").toInt(), 48);
    QCOMPARE(theme.property("fontWeight").toInt(), 700);
    QCOMPARE(theme.property("activeLineColor").value<QColor>(), QColor(0xff, 0, 0));
    QCOMPARE(theme.property("scrimColor").value<QColor>(), QColor(0, 0, 0xff));
    QCOMPARE(theme.property("horizontalAlignment").toString(), QStringLiteral("left"));
    QCOMPARE(theme.property("verticalAnchor").toDouble(), 0.3);
    QCOMPARE(theme.property("linesAbove").toInt(), 1);
    QCOMPARE(theme.property("linesBelow").toInt(), 6);
    QCOMPARE(theme.property("animationDurationMs").toInt(), 250);
    QCOMPARE(theme.property("inactiveScale").toDouble(), 0.5);
    QCOMPARE(theme.property("shadowOffsetPx").toInt(), 5);
}

void TestTheme::inheritsWhateverAThemeDoesNotMention() {
    Theme theme;
    theme.setFromJson(jsonFrom(R"({"name": "Minimal",
                                   "colors": {"activeLine": "#ff0000"}})"));

    // A theme may change one colour and say nothing else, which is what makes
    // writing one approachable.
    QCOMPARE(theme.property("name").toString(), QStringLiteral("Minimal"));
    QCOMPARE(theme.property("activeLineColor").value<QColor>(), QColor(0xff, 0, 0));
    QCOMPARE(theme.property("fontSizePx").toInt(), 34);
    QCOMPARE(theme.property("linesAbove").toInt(), 3);
    QCOMPARE(theme.property("animationDurationMs").toInt(), 400);
}

void TestTheme::ignoresAnUnreadableColour() {
    Theme theme;
    theme.setFromJson(jsonFrom(R"({"colors": {"activeLine": "not a colour"}})"));

    // Applying it would have left white text invisible on a white wallpaper.
    QCOMPARE(theme.property("activeLineColor").value<QColor>(), QColor(0xff, 0xff, 0xff));
}

void TestTheme::ignoresAnUnknownAlignment() {
    Theme theme;
    theme.setFromJson(jsonFrom(R"({"layout": {"horizontalAlignment": "diagonal"}})"));

    QCOMPARE(theme.property("horizontalAlignment").toString(), QStringLiteral("center"));
}

void TestTheme::clampsValuesOutOfRange_data() {
    QTest::addColumn<QByteArray>("json");
    QTest::addColumn<QString>("property");
    QTest::addColumn<QVariant>("expected");

    QTest::newRow("font far too large") << QByteArray(R"({"font": {"sizePx": 100000}})")
                                        << QStringLiteral("fontSizePx") << QVariant(400);
    QTest::newRow("font far too small")
        << QByteArray(R"({"font": {"sizePx": 0}})") << QStringLiteral("fontSizePx") << QVariant(8);
    QTest::newRow("anchor off the screen") << QByteArray(R"({"layout": {"verticalAnchor": 4.0}})")
                                           << QStringLiteral("verticalAnchor") << QVariant(0.95);
    QTest::newRow("negative opacity") << QByteArray(R"({"effects": {"scrimOpacity": -3.0}})")
                                      << QStringLiteral("scrimOpacity") << QVariant(0.0);
    QTest::newRow("absurd animation")
        << QByteArray(R"({"effects": {"animationDurationMs": 999999}})")
        << QStringLiteral("animationDurationMs") << QVariant(5000);
}

void TestTheme::clampsValuesOutOfRange() {
    QFETCH(QByteArray, json);
    QFETCH(QString, property);
    QFETCH(QVariant, expected);

    // A theme with a nonsensical number produces an odd looking view, never
    // an unusable one.
    Theme theme;
    theme.setFromJson(jsonFrom(json));
    QCOMPARE(theme.property(property.toUtf8().constData()), expected);
}

void TestTheme::survivesAnEmptyOrWrongShapedObject() {
    Theme theme;
    theme.setFromJson(QJsonObject{});
    QCOMPARE(theme.property("fontSizePx").toInt(), 34);

    theme.setFromJson(jsonFrom(R"({"font": "large", "layout": 3, "effects": null})"));
    QCOMPARE(theme.property("fontSizePx").toInt(), 34);
    QCOMPARE(theme.property("linesAbove").toInt(), 3);
}

void TestTheme::survivesAThemeOfTheWrongTypes() {
    Theme theme;
    theme.setFromJson(jsonFrom(R"({"name": 42,
                                   "font": {"sizePx": "big"},
                                   "layout": {"linesAbove": [1, 2]}})"));

    QCOMPARE(theme.property("name").toString(), QStringLiteral("Default"));
    QCOMPARE(theme.property("fontSizePx").toInt(), 34);
    QCOMPARE(theme.property("linesAbove").toInt(), 3);
}

void TestTheme::reportsEveryChange() {
    Theme theme;
    QSignalSpy spy(&theme, &Theme::changed);
    QVERIFY(spy.isValid());

    // A theme changes all at once or not at all, so there is one signal and
    // the view relays out once rather than once per setting.
    theme.setFromJson(jsonFrom(R"({"font": {"sizePx": 40}})"));
    QCOMPARE(spy.count(), 1);

    theme.resetToDefaults();
    QCOMPARE(spy.count(), 2);
}

void TestTheme::survivesARoundTrip() {
    Theme original;
    original.setFromJson(jsonFrom(R"({
        "name": "Placeholder",
        "font": {"family": "Placeholder Sans", "sizePx": 48},
        "colors": {"activeLine": "#ff0000"},
        "layout": {"horizontalAlignment": "right", "linesBelow": 2},
        "effects": {"inactiveScale": 0.7}
    })"));

    Theme restored;
    restored.setFromJson(original.toJson());

    QCOMPARE(restored.toJson(), original.toJson());
    QCOMPARE(restored.property("activeLineColor").value<QColor>(), QColor(0xff, 0, 0));
    QCOMPARE(restored.property("horizontalAlignment").toString(), QStringLiteral("right"));
}

void TestTheme::findsTheCompiledInTheme() {
    ThemeLoader loader;
    loader.setSearchPaths({});

    // The compiled-in theme is why a build straight out of the build
    // directory, with nothing installed, still draws something.
    QVERIFY(loader.availableThemes().contains(QString::fromUtf8(ThemeLoader::kDefaultThemeName)));

    const QJsonObject theme = loader.loadByName(QString::fromUtf8(ThemeLoader::kDefaultThemeName));
    QVERIFY(!theme.isEmpty());
    QCOMPARE(theme.value(QStringLiteral("name")).toString(), QStringLiteral("Default"));
}

void TestTheme::prefersAThemeEarlierInTheSearchPath() {
    const QByteArray overridden = R"({"name": "Overridden"})";

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(writeFile(QDir(directory.path()).filePath(QStringLiteral("default.json")), overridden));

    ThemeLoader loader;
    loader.setSearchPaths({directory.path()});

    // A theme the user wrote wins over the one that shipped with the same
    // name.
    const QJsonObject theme = loader.loadByName(QString::fromUtf8(ThemeLoader::kDefaultThemeName));
    QCOMPARE(theme.value(QStringLiteral("name")).toString(), QStringLiteral("Overridden"));
}

void TestTheme::listsEachNameOnce() {
    const QByteArray overridden = R"({"name": "Overridden"})";
    const QByteArray placeholder = R"({"name": "Placeholder"})";

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(writeFile(QDir(directory.path()).filePath(QStringLiteral("default.json")), overridden));
    QVERIFY(writeFile(QDir(directory.path()).filePath(QStringLiteral("placeholder.json")),
                      placeholder));

    ThemeLoader loader;
    loader.setSearchPaths({directory.path()});

    const QStringList names = loader.availableThemes();
    QCOMPARE(names.count(QStringLiteral("default")), 1);
    QVERIFY(names.contains(QStringLiteral("placeholder")));
}

void TestTheme::readsAThemeFromAPath() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QByteArray sidebar = R"({"name": "Sidebar"})";

    const QString path = QDir(directory.path()).filePath(QStringLiteral("sidebar.json"));
    QVERIFY(writeFile(path, sidebar));

    QCOMPARE(ThemeLoader::loadFromFile(path).value(QStringLiteral("name")).toString(),
             QStringLiteral("Sidebar"));
}

void TestTheme::returnsNothingForAMissingTheme() {
    ThemeLoader loader;
    loader.setSearchPaths({});

    QVERIFY(loader.loadByName(QStringLiteral("no-such-theme")).isEmpty());
    QVERIFY(loader.loadByName(QString{}).isEmpty());
}

void TestTheme::returnsNothingForABrokenFile() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QByteArray truncated = R"({"name": "Broken)";

    const QString path = QDir(directory.path()).filePath(QStringLiteral("broken.json"));
    QVERIFY(writeFile(path, truncated));

    // A broken theme leaves the view on its defaults rather than blank.
    QVERIFY(ThemeLoader::loadFromFile(path).isEmpty());

    Theme theme;
    theme.setFromJson(ThemeLoader::loadFromFile(path));
    QCOMPARE(theme.property("fontSizePx").toInt(), 34);
}

QTEST_GUILESS_MAIN(TestTheme)

#include "tst_theme.moc"
