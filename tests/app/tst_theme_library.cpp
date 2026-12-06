#include "app/theme_library.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "view/theme_loader.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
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

// A look that is not the default one, so that a document written out and
// read back again can be told apart from an empty one.
[[nodiscard]] StyleDocument someLook() {
    StyleDocument document = StyleDocument::defaults();
    document.setValue(kLyrics, kFontSize, 61);
    return document;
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
    void buildsTheThreeLinesPresetOutOfTheEngine();
    void buildsTheVinylPresetOutOfTheEngine();
    void buildsTheHaloPresetOutOfTheEngine();
    void buildsTheInkPresetOutOfTheEngine_data();
    void buildsTheInkPresetOutOfTheEngine();
    void buildsTheConcertPresetOutOfTheEngine();
    void marksThePresetsAsNotTheUsersOwn();
    void putsThePresetsBeforeTheUsersOwn();

    void savesAThemeThatCanBePickedAgain();
    void namesTheFileAfterTheTheme();
    void givesTheDocumentTheNameItWasSavedUnder();
    void replacesAThemeOfTheSameName();
    void letsTheUsersThemeWinOverAPresetOfTheSameName();

    void refusesANameNothingSurvivesOf_data();
    void refusesANameNothingSurvivesOf();
    void refusesToSaveWhereThereIsNowhereToSave();
    void turnsANameIntoAFileName_data();
    void turnsANameIntoAFileName();

    void readsAThemeFromAnywhere();
    void namesAThemeAfterItsFileWhenTheDocumentDoesNot();
    void readsAFileThatMentionsOneProperty();
    void refusesAFileThatIsNotATheme_data();
    void refusesAFileThatIsNotATheme();

    void writesAFileThatCanBeReadBack();
    void addsTheSuffixWhenTheUserDidNot();
    void saysWhyItCouldNotWrite();
};

void TestThemeLibrary::offersThePresetsThatShipWithTheApplication() {
    const Isolated world;

    // Compiled in, so there is a card for each of them on a machine where
    // nothing was installed beside the binary.
    const QList<ThemeLibrary::Theme> themes = world.library.themes();
    QVERIFY(!themes.isEmpty());
    QCOMPARE(countNamed(themes, QStringLiteral("Default")), 1);
}

void TestThemeLibrary::buildsTheThreeLinesPresetOutOfTheEngine() {
    const Isolated world;

    const ThemeLibrary::Theme theme =
        firstNamed(world.library.themes(), QStringLiteral("Three lines"));
    QVERIFY2(!theme.name.isEmpty(), "the Three lines preset is not installed");

    // One set of strings, made of the element type anybody can add and set
    // with numbers anybody could have typed. Nothing about this preset is a
    // special case in the code.
    const QString stringsType = QString::fromUtf8(lw::style::kStringsType);
    int sets = 0;

    for (const lw::style::StyleLayer& layer : theme.document.layers()) {
        if (layer.type != stringsType) {
            continue;
        }

        ++sets;
        QVERIFY2(lw::style::styleSchema().layer(layer.type) != nullptr, qPrintable(layer.type));

        // Three of them, close together and thin: a set of strings rather
        // than three lines across the screen.
        QCOMPARE(theme.document.value(layer.id, QStringLiteral("count")).toInt(), 3);
        QVERIFY(theme.document.value(layer.id, QStringLiteral("gap")).toReal() < 0.03);
        QVERIFY(theme.document.value(layer.id, QStringLiteral("thicknessPx")).toReal() <= 2.0);

        // Lit rather than outlined, and swinging a part of the screen
        // rather than a part of a line.
        QVERIFY(theme.document.value(layer.id, QStringLiteral("glow")).toReal() > 0.0);

        const qreal swing = theme.document.value(layer.id, QStringLiteral("amplitude")).toReal();
        QVERIFY2(swing > 0.04 && swing <= 0.1, qPrintable(QString::number(swing)));

        // However loud the song, bounded well short of the words.
        const qreal most = theme.document.value(layer.id, QStringLiteral("maxHeight")).toReal();
        QVERIFY2(most >= swing && most <= 0.2, qPrintable(QString::number(most)));

        // White unless the user asks for more.
        QCOMPARE(theme.document.value(layer.id, QStringLiteral("colorMode")).toString(),
                 QStringLiteral("white"));

        // Low on the screen, and the words sit above them, so a string that
        // is swinging its hardest never crosses a line of lyrics.
        const qreal below = theme.document.value(layer.id, QStringLiteral("y")).toReal();
        QVERIFY2(below > 0.5, qPrintable(QString::number(below)));
        QVERIFY(theme.document.value(kLyrics, QStringLiteral("offsetY")).toReal() < 0.0);
    }

    QCOMPARE(sets, 1);
}

void TestThemeLibrary::buildsTheVinylPresetOutOfTheEngine() {
    const Isolated world;

    const ThemeLibrary::Theme theme = firstNamed(world.library.themes(), QStringLiteral("Vinyl"));
    QVERIFY2(!theme.name.isEmpty(), "the Vinyl preset is not installed");

    const QString recordType = QString::fromUtf8(lw::style::kRecordType);
    int records = 0;

    for (const lw::style::StyleLayer& layer : theme.document.layers()) {
        if (layer.type != recordType) {
            continue;
        }

        ++records;
        QVERIFY2(lw::style::styleSchema().layer(layer.type) != nullptr, qPrintable(layer.type));

        // A record of a size somebody would put on a desktop, turning
        // slowly, with the words below it.
        const qreal size = theme.document.value(layer.id, QStringLiteral("size")).toReal();
        QVERIFY2(size > 0.2 && size < 0.8, qPrintable(QString::number(size)));

        const qreal speed =
            theme.document.value(layer.id, QStringLiteral("turnsPerMinute")).toReal();
        QVERIFY2(speed > 0.0 && speed <= 40.0, qPrintable(QString::number(speed)));

        // Above the middle, with the words under it rather than beside it:
        // the words follow the record rather than the anchor.
        const qreal middle = theme.document.value(layer.id, QStringLiteral("y")).toReal();
        QVERIFY(middle < 0.5);
        QVERIFY(theme.document.value(kLyrics, QStringLiteral("followsRecord")).toBool());
    }

    QCOMPARE(records, 1);

    // It turns with the playing rather than with the sound, so a card of it
    // moves on a machine that is not listening to anything.
    QVERIFY(theme.document.movesWithPlayback());
    QVERIFY(!theme.document.followsTheMusic());
}

void TestThemeLibrary::buildsTheHaloPresetOutOfTheEngine() {
    const Isolated world;

    const ThemeLibrary::Theme theme = firstNamed(world.library.themes(), QStringLiteral("Halo"));
    QVERIFY2(!theme.name.isEmpty(), "the Halo preset is not installed");

    const QString particlesType = QString::fromUtf8(lw::style::kParticlesType);
    int rings = 0;

    for (const lw::style::StyleLayer& layer : theme.document.layers()) {
        if (layer.type != particlesType) {
            continue;
        }

        ++rings;
        QVERIFY2(lw::style::styleSchema().layer(layer.type) != nullptr, qPrintable(layer.type));

        // A ring somebody would put on a desktop: big enough to be the
        // thing on screen, with a band of smoke rather than a drawn line.
        const qreal radius = theme.document.value(layer.id, QStringLiteral("radius")).toReal();
        QVERIFY2(radius > 0.1 && radius < 0.4, qPrintable(QString::number(radius)));

        const qreal band = theme.document.value(layer.id, QStringLiteral("band")).toReal();
        QVERIFY2(band > 0.01 && band < radius, qPrintable(QString::number(band)));

        // White, soft and calm unless the user asks for more.
        QCOMPARE(theme.document.value(layer.id, QStringLiteral("colorMode")).toString(),
                 QStringLiteral("white"));
        QVERIFY(!theme.document.value(layer.id, QStringLiteral("cycleColors")).toBool());

        // One particle carries very little light, because thousands of them
        // are added together.
        const qreal brightness =
            theme.document.value(layer.id, QStringLiteral("brightness")).toReal();
        QVERIFY2(brightness > 0.0 && brightness < 0.2, qPrintable(QString::number(brightness)));

        // It answers the beat without being thrown about by it.
        const qreal beat = theme.document.value(layer.id, QStringLiteral("beat")).toReal();
        QVERIFY2(beat > 0.1 && beat <= 0.7, qPrintable(QString::number(beat)));

        // Above the middle, with the words below rather than across it.
        const qreal middle = theme.document.value(layer.id, QStringLiteral("y")).toReal();
        QVERIFY2(middle < 0.5, qPrintable(QString::number(middle)));
        QVERIFY(theme.document.value(kLyrics, QStringLiteral("offsetY")).toReal() > 0.0);
    }

    QCOMPARE(rings, 1);

    // It follows the sound rather than the playing, which is also what
    // makes a card of it move: the editor hands its cards a pretend beat.
    QVERIFY(theme.document.followsTheMusic());
    QVERIFY(!theme.document.movesWithPlayback());
}

void TestThemeLibrary::buildsTheInkPresetOutOfTheEngine_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("look");
    QTest::addColumn<QString>("paper");
    QTest::addColumn<bool>("lightInk");

    // A drop of ink that takes its colour from the wallpaper under it, and
    // the older filaments, light strands added to the wallpaper. Both keep
    // a light colour and light words for where there is nothing to read.
    QTest::newRow("ink") << QStringLiteral("Ink") << QStringLiteral("drop")
                         << QStringLiteral("auto") << true;
    QTest::newRow("filaments") << QStringLiteral("Filaments") << QStringLiteral("filaments")
                               << QStringLiteral("light") << true;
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

    // It follows the sound rather than the playing, which is also what
    // makes a card of it move: the editor hands its cards a pretend beat.
    QVERIFY(theme.document.followsTheMusic());
    QVERIFY(!theme.document.movesWithPlayback());
}

void TestThemeLibrary::buildsTheConcertPresetOutOfTheEngine() {
    const Isolated world;

    const ThemeLibrary::Theme theme =
        firstNamed(world.library.themes(), QStringLiteral("Concert"));
    QVERIFY2(!theme.name.isEmpty(), "the Concert preset is not installed");

    const QString lightsType = QString::fromUtf8(lw::style::kLightsType);
    int rigs = 0;
    bool behindTheWords = false;

    for (const lw::style::StyleLayer& layer : theme.document.layers()) {
        if (layer.id == kLyrics) {
            break;
        }

        if (layer.type != lightsType) {
            continue;
        }

        ++rigs;
        behindTheWords = true;
        QVERIFY2(lw::style::styleSchema().layer(layer.type) != nullptr, qPrintable(layer.type));

        // A handful of heads, narrow enough to be beams rather than a wash.
        const int heads = theme.document.value(layer.id, QStringLiteral("beams")).toInt();
        QVERIFY2(heads >= 2 && heads <= 6, qPrintable(QString::number(heads)));

        const qreal wide = theme.document.value(layer.id, QStringLiteral("beamWidth")).toReal();
        QVERIFY2(wide > 0.0 && wide < 0.12, qPrintable(QString::number(wide)));

        // Seen through smoke, which is what makes them beams at all.
        QVERIFY(theme.document.value(layer.id, QStringLiteral("haze")).toReal() > 0.2);

        // Kept a desktop: modest under its cap, and the flashes gentle.
        const qreal cap = theme.document.value(layer.id, QStringLiteral("brightnessCap")).toReal();
        QVERIFY2(cap > 0.1 && cap <= 0.7, qPrintable(QString::number(cap)));

        const qreal flash = theme.document.value(layer.id, QStringLiteral("flashStrength")).toReal();
        QVERIFY2(flash <= 0.6, qPrintable(QString::number(flash)));

        // And coloured by the song rather than by a choice made for it.
        QCOMPARE(theme.document.value(layer.id, QStringLiteral("palette")).toString(),
                 QStringLiteral("auto"));
        QVERIFY(theme.document.value(layer.id, QStringLiteral("followSpot")).toBool());
    }

    QCOMPARE(rigs, 1);
    QVERIFY2(behindTheWords, "the lights are in front of the words");

    // Dark round the words, which is a stage between sets.
    const QColor dim(theme.document.resolved(QStringLiteral("background"))
                         .value(QStringLiteral("dimColor"))
                         .toString());
    QVERIFY2(dim.lightness() < 40, qPrintable(dim.name()));

    QVERIFY(theme.document.followsTheMusic());
    QVERIFY(!theme.document.movesWithPlayback());
}

void TestThemeLibrary::marksThePresetsAsNotTheUsersOwn() {
    const Isolated world;

    for (const ThemeLibrary::Theme& theme : world.library.themes()) {
        QVERIFY2(!theme.yours, qPrintable(theme.name));
    }
}

void TestThemeLibrary::putsThePresetsBeforeTheUsersOwn() {
    Isolated world;
    QVERIFY(world.library.save(QStringLiteral("Mine"), someLook(), nullptr, nullptr));

    const QList<ThemeLibrary::Theme> themes = world.library.themes();
    QVERIFY(themes.size() > 1);

    // Whatever the user saved comes last, which is what lets the list show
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

void TestThemeLibrary::savesAThemeThatCanBePickedAgain() {
    Isolated world;

    ThemeLibrary::Theme saved;
    QString error;
    QVERIFY2(world.library.save(QStringLiteral("Night sky"), someLook(), &saved, &error),
             qPrintable(error));

    QCOMPARE(saved.name, QStringLiteral("Night sky"));
    QVERIFY(saved.yours);

    const ThemeLibrary::Theme found =
        firstNamed(world.library.themes(), QStringLiteral("Night sky"));
    QVERIFY(found.yours);
    QCOMPARE(found.document.value(kLyrics, kFontSize).toInt(), 61);
}

void TestThemeLibrary::namesTheFileAfterTheTheme() {
    Isolated world;
    QVERIFY(world.library.save(QStringLiteral("Night sky"), someLook(), nullptr, nullptr));

    // A theme is a file somebody can find, copy and send on, so the file is
    // called what the theme is called.
    QVERIFY(QFile::exists(QDir(world.directory.path()).filePath(QStringLiteral("night-sky.json"))));
}

void TestThemeLibrary::givesTheDocumentTheNameItWasSavedUnder() {
    Isolated world;

    ThemeLibrary::Theme saved;
    QVERIFY(world.library.save(
        QStringLiteral("Night sky"), StyleDocument::defaults(), &saved, nullptr));

    // The name is part of the look from now on, so that what the editor
    // calls it and what the card calls it are one thing.
    QCOMPARE(saved.document.name(), QStringLiteral("Night sky"));
}

void TestThemeLibrary::replacesAThemeOfTheSameName() {
    Isolated world;
    QVERIFY(
        world.library.save(QStringLiteral("Mine"), StyleDocument::defaults(), nullptr, nullptr));
    QVERIFY(world.library.save(QStringLiteral("Mine"), someLook(), nullptr, nullptr));

    const QList<ThemeLibrary::Theme> themes = world.library.themes();
    QCOMPARE(countNamed(themes, QStringLiteral("Mine")), 1);
    QCOMPARE(firstNamed(themes, QStringLiteral("Mine")).document.value(kLyrics, kFontSize).toInt(),
             61);
}

void TestThemeLibrary::letsTheUsersThemeWinOverAPresetOfTheSameName() {
    Isolated world;
    QVERIFY(world.library.save(QStringLiteral("Default"), someLook(), nullptr, nullptr));

    // The loader has always preferred the user's own file. The list says the
    // same thing, so that what a card shows is what would be loaded.
    const QList<ThemeLibrary::Theme> themes = world.library.themes();
    QCOMPARE(countNamed(themes, QStringLiteral("Default")), 1);

    const ThemeLibrary::Theme found = firstNamed(themes, QStringLiteral("Default"));
    QVERIFY(found.yours);
    QCOMPARE(found.document.value(kLyrics, kFontSize).toInt(), 61);
}

void TestThemeLibrary::refusesANameNothingSurvivesOf_data() {
    QTest::addColumn<QString>("name");

    QTest::newRow("nothing") << QString{};
    QTest::newRow("spaces") << QStringLiteral("   ");
    QTest::newRow("punctuation") << QStringLiteral("!!!");
    QTest::newRow("dashes") << QStringLiteral("- - -");
}

void TestThemeLibrary::refusesANameNothingSurvivesOf() {
    QFETCH(QString, name);

    Isolated world;

    QString error;
    QVERIFY(!world.library.save(name, someLook(), nullptr, &error));

    // Refusing without saying why would leave the user pressing the button
    // again.
    QVERIFY(!error.isEmpty());
}

void TestThemeLibrary::refusesToSaveWhereThereIsNowhereToSave() {
    ThemeLoader loader;
    ThemeLibrary library(loader, QString{});

    QString error;
    QVERIFY(!library.save(QStringLiteral("Mine"), someLook(), nullptr, &error));
    QVERIFY(!error.isEmpty());
}

void TestThemeLibrary::turnsANameIntoAFileName_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("fileName");

    QTest::newRow("one word") << QStringLiteral("Cinema") << QStringLiteral("cinema");
    QTest::newRow("two words") << QStringLiteral("Night sky") << QStringLiteral("night-sky");
    QTest::newRow("punctuation") << QStringLiteral("My  theme!  (2)")
                                 << QStringLiteral("my-theme-2");
    QTest::newRow("trimmed") << QStringLiteral("  edges  ") << QStringLiteral("edges");
    QTest::newRow("nothing usable") << QStringLiteral("***") << QString{};

    // Letters outside the English alphabet are letters too: a file somebody
    // recognises is worth more than a row of dashes.
    QTest::newRow("other letters")
        << QString::fromUtf8("Gece Mavisi") << QStringLiteral("gece-mavisi");
}

void TestThemeLibrary::turnsANameIntoAFileName() {
    QFETCH(QString, name);
    QFETCH(QString, fileName);

    QCOMPARE(ThemeLibrary::fileNameFor(name), fileName);
}

void TestThemeLibrary::readsAThemeFromAnywhere() {
    Isolated world;

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    const QString path = QDir(elsewhere.path()).filePath(QStringLiteral("brought-in.json"));
    QVERIFY(!world.library.exportTo(path, someLook(), nullptr).isEmpty());

    ThemeLibrary::Theme theme;
    QString error;
    QVERIFY2(world.library.read(path, &theme, &error), qPrintable(error));

    QCOMPARE(theme.document.value(kLyrics, kFontSize).toInt(), 61);

    // Reading is not keeping: the file is still wherever it was.
    QVERIFY(!theme.yours);
}

void TestThemeLibrary::namesAThemeAfterItsFileWhenTheDocumentDoesNot() {
    Isolated world;

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    const QString path = QDir(elsewhere.path()).filePath(QStringLiteral("no-name-inside.json"));
    QVERIFY(writeFile(path, QByteArrayLiteral(R"({"schemaVersion": 1, "layers": []})")));

    ThemeLibrary::Theme theme;
    QVERIFY(world.library.read(path, &theme, nullptr));
    QCOMPARE(theme.name, QStringLiteral("no-name-inside"));
}

void TestThemeLibrary::readsAFileThatMentionsOneProperty() {
    Isolated world;

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    const QString path = QDir(elsewhere.path()).filePath(QStringLiteral("tiny.json"));
    QVERIFY(writeFile(path, QByteArrayLiteral(R"({
        "schemaVersion": 1,
        "name": "Tiny",
        "layers": [
            {"id": "lyrics", "type": "lyrics", "properties": {"fontSizePx": 99}}
        ]
    })")));

    ThemeLibrary::Theme theme;
    QVERIFY(world.library.read(path, &theme, nullptr));

    QCOMPARE(theme.name, QStringLiteral("Tiny"));
    QCOMPARE(theme.document.value(kLyrics, kFontSize).toInt(), 99);

    // Everything the file does not mention arrives at its default, which is
    // what makes a theme file worth writing by hand.
    QCOMPARE(theme.document.value(kLyrics, QStringLiteral("linesAbove")).toInt(),
             StyleDocument::defaults().value(kLyrics, QStringLiteral("linesAbove")).toInt());
}

void TestThemeLibrary::refusesAFileThatIsNotATheme_data() {
    QTest::addColumn<QByteArray>("contents");
    QTest::addColumn<bool>("write");

    QTest::newRow("no such file") << QByteArray{} << false;
    QTest::newRow("words") << QByteArrayLiteral("this is not a theme") << true;
    QTest::newRow("a list") << QByteArrayLiteral("[1, 2, 3]") << true;
    QTest::newRow("nothing at all") << QByteArray{} << true;
}

void TestThemeLibrary::refusesAFileThatIsNotATheme() {
    QFETCH(QByteArray, contents);
    QFETCH(bool, write);

    Isolated world;

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    const QString path = QDir(elsewhere.path()).filePath(QStringLiteral("whatever.json"));
    if (write) {
        QVERIFY(writeFile(path, contents));
    }

    QString error;
    QVERIFY(!world.library.read(path, nullptr, &error));
    QVERIFY(!error.isEmpty());
}

void TestThemeLibrary::writesAFileThatCanBeReadBack() {
    Isolated world;

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    StyleDocument sent = someLook();
    sent.setName(QStringLiteral("Handed over"));

    const QString path = QDir(elsewhere.path()).filePath(QStringLiteral("handed-over.json"));
    QString error;
    QCOMPARE(world.library.exportTo(path, sent, &error), path);
    QVERIFY(error.isEmpty());

    ThemeLibrary::Theme theme;
    QVERIFY(world.library.read(path, &theme, nullptr));

    // What leaves this machine is what arrives on the next one.
    QCOMPARE(theme.document, sent);
}

void TestThemeLibrary::addsTheSuffixWhenTheUserDidNot() {
    Isolated world;

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    const QString asked = QDir(elsewhere.path()).filePath(QStringLiteral("no-suffix"));
    const QString written = world.library.exportTo(asked, someLook(), nullptr);

    QCOMPARE(written, asked + QStringLiteral(".json"));
    QVERIFY(QFile::exists(written));
}

void TestThemeLibrary::saysWhyItCouldNotWrite() {
    Isolated world;

    // A directory that is not there, which is what a path typed by hand
    // tends to be.
    const QString path =
        QDir(world.directory.path()).filePath(QStringLiteral("nowhere/deeper/theme.json"));

    QString error;
    QVERIFY(world.library.exportTo(path, someLook(), &error).isEmpty());
    QVERIFY(!error.isEmpty());
}

QTEST_GUILESS_MAIN(TestThemeLibrary)

#include "tst_theme_library.moc"
