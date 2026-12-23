#include "app/theme_library.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "view/theme_loader.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>

using lw::app::ThemeLibrary;
using lw::style::StyleDocument;
using lw::view::ThemeLoader;

namespace {

const QString kLyrics = QStringLiteral("lyrics");
const QString kFontSize = QStringLiteral("fontSizePx");

[[nodiscard]] bool writeFile(const QString& path, const QByteArray& contents) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    return file.write(contents) == contents.size();
}

// A look that is not the default one, so that a document read back from a
// file can be told apart from an empty one.
[[nodiscard]] StyleDocument someLook() {
    StyleDocument document = StyleDocument::defaults();
    document.setValue(kLyrics, kFontSize, 61);
    return document;
}

// A theme file of the user's own, as one is put in the directory by hand.
[[nodiscard]] bool putTheme(const QTemporaryDir& directory,
                            const QString& fileName,
                            StyleDocument document,
                            const QString& name) {
    document.setName(name);
    return writeFile(QDir(directory.path()).filePath(fileName),
                     QJsonDocument(document.toJson()).toJson());
}

[[nodiscard]] int countNamed(const QList<ThemeLibrary::Theme>& themes, const QString& name) {
    int found = 0;
    for (const ThemeLibrary::Theme& theme : themes) {
        if (theme.name == name) {
            ++found;
        }
    }
    return found;
}

[[nodiscard]] ThemeLibrary::Theme firstNamed(const QList<ThemeLibrary::Theme>& themes,
                                             const QString& name) {
    for (const ThemeLibrary::Theme& theme : themes) {
        if (theme.name == name) {
            return theme;
        }
    }
    return {};
}

// A library that can see one directory of its own, and the presets.
//
// The machine this runs on has a themes directory of its own, and a test
// that found what is in it would pass or fail by what somebody happened to
// have saved there.
struct Isolated {
    QTemporaryDir directory;
    ThemeLoader loader;
    ThemeLibrary library;

    Isolated() : library(loader, directory.path()) {
        loader.setSearchPaths({directory.path()});
    }
};

}  // namespace

class TestThemeLibrary : public QObject {
    Q_OBJECT

private slots:
    void offersThePresetsThatShipWithTheApplication();
    void buildsTheInkPresetOutOfTheEngine_data();
    void buildsTheInkPresetOutOfTheEngine();
    void leavesEveryPresetWithoutAddedLight();
    void marksThePresetsAsNotTheUsersOwn();
    void putsThePresetsBeforeTheUsersOwn();

    void letsTheUsersThemeWinOverAPresetOfTheSameName();

    void namesAThemeAfterItsFileWhenTheDocumentDoesNot();
    void readsAFileThatMentionsOneProperty();
    void leavesOutAFileThatIsNotATheme_data();
    void leavesOutAFileThatIsNotATheme();
};

void TestThemeLibrary::offersThePresetsThatShipWithTheApplication() {
    const Isolated world;

    // Compiled in, so there is a card for each of them on a machine where
    // nothing was installed beside the binary.
    const QList<ThemeLibrary::Theme> themes = world.library.themes();
    QVERIFY(!themes.isEmpty());
    QCOMPARE(countNamed(themes, QStringLiteral("Default")), 1);
}

void TestThemeLibrary::buildsTheInkPresetOutOfTheEngine_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("look");
    QTest::addColumn<QString>("paper");
    QTest::addColumn<bool>("lightInk");

    // The filaments, light strands added to the wallpaper, with a light
    // colour and light words for where there is nothing to read.
    QTest::newRow("filaments") << QStringLiteral("Filaments") << QStringLiteral("filaments")
                               << QStringLiteral("light") << true;
}

void TestThemeLibrary::leavesEveryPresetWithoutAddedLight() {
    // Added light is there for a theme to ask for. None of the ones that
    // come with the application does yet.
    const Isolated world;

    const auto themes = world.library.themes();
    QVERIFY(!themes.isEmpty());

    for (const ThemeLibrary::Theme& theme : themes) {
        for (const lw::style::StyleLayer& layer : theme.document.layers()) {
            const QVariant blend = theme.document.value(layer.id, QStringLiteral("blendMode"));
            QVERIFY2(!blend.isValid() || blend.toString() == QStringLiteral("normal"),
                     qPrintable(theme.name + QStringLiteral(": ") + layer.id));
        }
    }
}

void TestThemeLibrary::buildsTheInkPresetOutOfTheEngine() {
    QFETCH(QString, name);
    QFETCH(QString, look);
    QFETCH(QString, paper);
    QFETCH(bool, lightInk);

    const Isolated world;

    const ThemeLibrary::Theme theme = firstNamed(world.library.themes(), name);
    QVERIFY2(!theme.name.isEmpty(), qPrintable(name + QStringLiteral(" is not installed")));

    const QString inkType = QString::fromUtf8(lw::style::kInkType);
    int sheets = 0;

    for (const lw::style::StyleLayer& layer : theme.document.layers()) {
        if (layer.type != inkType) {
            continue;
        }

        ++sheets;
        QVERIFY2(lw::style::styleSchema().layer(layer.type) != nullptr, qPrintable(layer.type));

        // A sheet big enough to be the thing on screen.
        const qreal wide = theme.document.value(layer.id, QStringLiteral("width")).toReal();
        const qreal tall = theme.document.value(layer.id, QStringLiteral("height")).toReal();
        QVERIFY2(wide > 0.5 && tall > 0.5,
                 qPrintable(QString::number(wide) + QStringLiteral("x") + QString::number(tall)));

        // Strands long enough to read as strands, and lines thin enough to
        // read as lines. A dozen places kept is a dash, and a line four
        // pixels wide at this height is a brush stroke.
        const qreal places = theme.document.value(layer.id, QStringLiteral("trailLength")).toReal();
        QVERIFY2(places >= 24.0 && places <= 64.0, qPrintable(QString::number(places)));

        const qreal wideLine = theme.document.value(layer.id, QStringLiteral("lineWidth")).toReal();
        QVERIFY2(wideLine > 0.0 && wideLine < 0.0025, qPrintable(QString::number(wideLine)));

        // And no blur on them, which is the whole difference between this
        // and the haze it replaced.
        QCOMPARE(theme.document.value(layer.id, QStringLiteral("depth")).toReal(), 0.0);

        QCOMPARE(theme.document.value(layer.id, QStringLiteral("look")).toString(), look);
        QCOMPARE(theme.document.value(layer.id, QStringLiteral("paperMode")).toString(), paper);

        // Light ink, for a dark ground or for adding to the wallpaper.
        const QColor ink(theme.document.value(layer.id, QStringLiteral("color")).toString());
        QVERIFY2(lightInk ? ink.lightness() > 180 : ink.lightness() < 60, qPrintable(ink.name()));

        // Ink in the line, but not a solid one. A strand is drawn once, at
        // a pixel wide, so most of what it lays down is edge: the number
        // that reads as faint here is much larger than the one that read as
        // faint when a stroke was thousands of overlapping dabs.
        const qreal strength = theme.document.value(layer.id, QStringLiteral("strength")).toReal();
        QVERIFY2(strength > 0.0 && strength < 0.9, qPrintable(QString::number(strength)));

        // And it answers the beat, which is what throws the tendrils out.
        const qreal burst = theme.document.value(layer.id, QStringLiteral("burst")).toReal();
        QVERIFY2(burst > 0.2, qPrintable(QString::number(burst)));
    }

    QCOMPARE(sheets, 1);

    // The words are the same way round as the ink, because they are over
    // the same ground the strands are. Read as the document resolves them rather than as
    // it stores them: a colour left at its default is not stored at all,
    // and a key that does not exist reads as black, which would make this
    // pass for the wrong reason.
    const QVariantMap words = theme.document.resolved(kLyrics);
    QVERIFY2(words.contains(QStringLiteral("activeColor")), "the lyrics have no active colour");

    const QColor lit(words.value(QStringLiteral("activeColor")).toString());
    QVERIFY2(lit.isValid() && (lightInk ? lit.lightness() > 180 : lit.lightness() < 60),
             qPrintable(lit.name()));

    // It follows the sound, which is also what makes a card of it move: the
    // editor hands its cards a pretend beat.
    QVERIFY(theme.document.followsTheMusic());
}

void TestThemeLibrary::marksThePresetsAsNotTheUsersOwn() {
    const Isolated world;

    for (const ThemeLibrary::Theme& theme : world.library.themes()) {
        QVERIFY2(!theme.yours, qPrintable(theme.name));
    }
}

void TestThemeLibrary::putsThePresetsBeforeTheUsersOwn() {
    Isolated world;
    QVERIFY(putTheme(world.directory, QStringLiteral("mine.json"), someLook(),
                     QStringLiteral("Mine")));

    const QList<ThemeLibrary::Theme> themes = world.library.themes();
    QVERIFY(themes.size() > 1);

    // The user's own come last, which is what lets the list show
    // two headings without sorting anything itself.
    bool seenYours = false;
    for (const ThemeLibrary::Theme& theme : themes) {
        if (theme.yours) {
            seenYours = true;
        } else {
            QVERIFY2(!seenYours, qPrintable(theme.name));
        }
    }

    QVERIFY(seenYours);
}

void TestThemeLibrary::letsTheUsersThemeWinOverAPresetOfTheSameName() {
    Isolated world;
    QVERIFY(putTheme(world.directory, QStringLiteral("default.json"), someLook(),
                     QStringLiteral("Default")));

    // The loader has always preferred the user's own file. The list says the
    // same thing, so that what a card shows is what would be loaded.
    const QList<ThemeLibrary::Theme> themes = world.library.themes();
    QCOMPARE(countNamed(themes, QStringLiteral("Default")), 1);

    const ThemeLibrary::Theme found = firstNamed(themes, QStringLiteral("Default"));
    QVERIFY(found.yours);
    QCOMPARE(found.document.value(kLyrics, kFontSize).toInt(), 61);
}

void TestThemeLibrary::namesAThemeAfterItsFileWhenTheDocumentDoesNot() {
    Isolated world;
    QVERIFY(writeFile(
        QDir(world.directory.path()).filePath(QStringLiteral("no-name-inside.json")),
        QByteArrayLiteral(R"({"schemaVersion": 1, "layers": []})")));

    QCOMPARE(countNamed(world.library.themes(), QStringLiteral("no-name-inside")), 1);
}

void TestThemeLibrary::readsAFileThatMentionsOneProperty() {
    Isolated world;
    QVERIFY(writeFile(QDir(world.directory.path()).filePath(QStringLiteral("tiny.json")),
                      QByteArrayLiteral(R"({
        "schemaVersion": 1,
        "name": "Tiny",
        "layers": [
            {"id": "lyrics", "type": "lyrics", "properties": {"fontSizePx": 99}}
        ]
    })")));

    const ThemeLibrary::Theme theme =
        firstNamed(world.library.themes(), QStringLiteral("Tiny"));
    QVERIFY(theme.yours);
    QCOMPARE(theme.document.value(kLyrics, kFontSize).toInt(), 99);

    // Everything the file does not mention arrives at its default, which is
    // what makes a theme file worth writing by hand.
    QCOMPARE(theme.document.value(kLyrics, QStringLiteral("linesAbove")).toInt(),
             StyleDocument::defaults().value(kLyrics, QStringLiteral("linesAbove")).toInt());
}

void TestThemeLibrary::leavesOutAFileThatIsNotATheme_data() {
    QTest::addColumn<QByteArray>("contents");

    QTest::newRow("words") << QByteArrayLiteral("this is not a theme");
    QTest::newRow("a list") << QByteArrayLiteral("[1, 2, 3]");
    QTest::newRow("nothing at all") << QByteArray{};
}

void TestThemeLibrary::leavesOutAFileThatIsNotATheme() {
    QFETCH(QByteArray, contents);

    Isolated world;
    const qsizetype before = world.library.themes().size();
    QVERIFY(before > 0);

    // One bad file is not a reason to offer the user nothing.
    QVERIFY(writeFile(QDir(world.directory.path()).filePath(QStringLiteral("whatever.json")),
                      contents));
    QCOMPARE(world.library.themes().size(), before);
}

QTEST_GUILESS_MAIN(TestThemeLibrary)

#include "tst_theme_library.moc"
