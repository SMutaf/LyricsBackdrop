#include "app/theme_library.h"
#include "app/theme_model.h"
#include "style/style_document.h"
#include "style/style_model.h"
#include "view/theme_loader.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QList>
#include <QModelIndex>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QVariant>

using lw::app::ThemeLibrary;
using lw::app::ThemeModel;
using lw::style::StyleDocument;
using lw::style::StyleModel;

namespace {

const QString kLyrics = QStringLiteral("lyrics");
const QString kFontSize = QStringLiteral("fontSizePx");

[[nodiscard]] StyleDocument someLook() {
    StyleDocument document = StyleDocument::defaults();
    document.setValue(kLyrics, kFontSize, 61);
    return document;
}

// A library that can see one directory of its own, and the presets. The real
// one would show whatever is in the configuration directory of the machine
// this runs on.
struct Isolated {
    QTemporaryDir directory;
    lw::view::ThemeLoader loader;
    ThemeLibrary library;
    ThemeModel model;

    Isolated() : library(loader, directory.path()), model(library) {
        loader.setSearchPaths({directory.path()});
        model.refresh();
    }
};

[[nodiscard]] QVariant roleOf(const ThemeModel& model, int row, int role) {
    return model.data(model.index(row, 0), role);
}

// Whether a document has anything besides the words and the ground.
[[nodiscard]] bool sceneOf(const StyleDocument& document) {
    for (const lw::style::StyleLayer& layer : document.layers()) {
        if (layer.type != kLyrics && layer.type != QStringLiteral("background")) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] StyleDocument themeCalled(const ThemeLibrary& library, const QString& name) {
    for (const ThemeLibrary::Theme& theme : library.themes()) {
        if (theme.name == name) {
            return theme.document;
        }
    }
    return {};
}

[[nodiscard]] int rowCalled(const ThemeModel& model, const QString& name) {
    for (int row = 0; row < model.rowCount(); ++row) {
        if (roleOf(model, row, ThemeModel::NameRole).toString() == name) {
            return row;
        }
    }
    return -1;
}

[[nodiscard]] bool writeFile(const QString& path, const QByteArray& contents) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    return file.write(contents) == contents.size();
}

}  // namespace

class TestThemeModel : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();

    void offersACardForEveryTheme();
    void saysEnoughAboutEachCardToDrawIt();
    void groupsThePresetsApartFromTheUsersOwn();
    void givesEachCardTheLookItDraws();

    void marksTheCardTheLookCameFrom();
    void keepsTheMarkAndCanPutBackAChangedTheme();

    void handsOverTheWholeThemeWhenACardIsChosen();
    void ignoresACardThatIsNotThere();
    void takesTheThemeAwayAndLeavesTheWords();

    void addsACardWhenTheLookIsSaved();
    void takesTheSavedThemeAsTheLook();
    void saysWhyALookCouldNotBeSaved();
    void offersTheNameOfTheLookForSaving();

    void bringsInAThemeFromAFile();
    void keepsAThemeItBroughtIn();
    void saysWhyAFileCouldNotBeBroughtIn();

    void writesTheLookToAFile();
    void saysWhyItCouldNotWriteTheFile();
};

void TestThemeModel::initTestCase() {
    qRegisterMetaType<StyleDocument>();
}

void TestThemeModel::offersACardForEveryTheme() {
    const Isolated world;

    // A theme is what moves to the music, so the themes of words alone are
    // not among them; the words are chosen apart, and the built-in ones
    // held back for now are not offered. Nor is having none, which is a
    // button of its own.
    int withScene = 0;
    for (const ThemeLibrary::Theme& theme : world.library.themes()) {
        if (!theme.yours && ThemeModel::demoThemes().contains(theme.fileName)) {
            continue;
        }
        if (sceneOf(theme.document)) {
            ++withScene;
        }
    }

    QCOMPARE(world.model.rowCount(), withScene);
    QCOMPARE(rowCalled(world.model, QStringLiteral("None")), -1);

    // In the order set for them, with every one of them placed.
    QCOMPARE(roleOf(world.model, 0, ThemeModel::NameRole).toString(), QStringLiteral("Silk"));
    QCOMPARE(rowCalled(world.model, QStringLiteral("Orb")), 1);
    QCOMPARE(ThemeModel::themeOrder().size(), withScene);

    // The ones drawn anew stand beside the ones they came from.
    for (const char* name : {"Cover Lens", "Silk", "Block Heart", "Sound Sea", "Spectrum",
                             "Pixel Heart", "Particle Field"}) {
        QVERIFY2(rowCalled(world.model, QString::fromUtf8(name)) >= 0, name);
    }

    // And the ones taken out are gone, the glass bars being one of the
    // spectrum's looks instead.
    for (const char* name : {"Circular Equalizer", "Milkdrop Flow", "Glass Bars", "Galaxy",
                             "Spiral Galaxy", "Three lines"}) {
        QVERIFY2(rowCalled(world.model, QString::fromUtf8(name)) == -1, name);
    }
    QCOMPARE(rowCalled(world.model, QStringLiteral("Sidebar")), -1);
}

void TestThemeModel::saysEnoughAboutEachCardToDrawIt() {
    const Isolated world;

    for (int row = 0; row < world.model.rowCount(); ++row) {
        QVERIFY(!roleOf(world.model, row, ThemeModel::NameRole).toString().isEmpty());
        QVERIFY(!roleOf(world.model, row, ThemeModel::SectionRole).toString().isEmpty());
        QVERIFY(roleOf(world.model, row, ThemeModel::LookRole).value<QObject*>() != nullptr);
    }
}

void TestThemeModel::groupsThePresetsApartFromTheUsersOwn() {
    Isolated world;
    QVERIFY(world.library.save(QStringLiteral("Mine"), someLook(), nullptr, nullptr));
    world.model.refresh();

    // After all of the others.
    const int mine = rowCalled(world.model, QStringLiteral("Mine"));
    QCOMPARE(mine, world.model.rowCount() - 1);
    QVERIFY(roleOf(world.model, mine, ThemeModel::YoursRole).toBool());

    // The heading each card sits under comes from the model, because the
    // list has to be grouped by something it offers.
    const QString ours = roleOf(world.model, mine, ThemeModel::SectionRole).toString();
    const QString theirs = roleOf(world.model, 0, ThemeModel::SectionRole).toString();
    QVERIFY(ours != theirs);
}

void TestThemeModel::givesEachCardTheLookItDraws() {
    const Isolated world;

    for (const ThemeLibrary::Theme& theme : world.library.themes()) {
        const int row = rowCalled(world.model, theme.name);
        if (row < 0) {
            continue;
        }

        auto* look = qobject_cast<StyleModel*>(
            roleOf(world.model, row, ThemeModel::LookRole).value<QObject*>());

        // A card is the real view drawing this theme's scene, and only its
        // scene: the words are not what choosing it changes.
        StyleDocument expected = theme.document;
        expected.setLayerEnabled(kLyrics, false);

        QVERIFY(look != nullptr);
        QCOMPARE(look->document(), expected);
    }
}

void TestThemeModel::marksTheCardTheLookCameFrom() {
    Isolated world;
    const int row = rowCalled(world.model, QStringLiteral("Orb"));
    QVERIFY(row >= 0);

    // The words are the user's own, whatever they are: the mark is about
    // the scene.
    StyleDocument current = themeCalled(world.library, QStringLiteral("Orb"));
    QVERIFY(current.setValue(kLyrics, kFontSize, 61));
    world.model.setCurrentDocument(current);

    for (int each = 0; each < world.model.rowCount(); ++each) {
        QCOMPARE(roleOf(world.model, each, ThemeModel::IsCurrentRole).toBool(), each == row);
    }
}

void TestThemeModel::keepsTheMarkAndCanPutBackAChangedTheme() {
    Isolated world;
    QVERIFY(rowCalled(world.model, QStringLiteral("Orb")) >= 0);

    StyleDocument edited = themeCalled(world.library, QStringLiteral("Orb"));
    bool changed = false;
    for (const lw::style::StyleLayer& layer : edited.layers()) {
        if (layer.type == QStringLiteral("shadertoy")) {
            changed = edited.setLayerEnabled(layer.id, false);
        }
    }
    QVERIFY(changed);
    world.model.setCurrentDocument(edited);

    // Changed, it is still that theme, and can be put back to how it came.
    const int row = rowCalled(world.model, QStringLiteral("Orb"));
    for (int each = 0; each < world.model.rowCount(); ++each) {
        QCOMPARE(roleOf(world.model, each, ThemeModel::IsCurrentRole).toBool(), each == row);
    }
    QVERIFY(world.model.currentEdited());

    QSignalSpy taken(&world.model, &ThemeModel::taken);
    world.model.restoreCurrent();
    QCOMPARE(taken.count(), 1);
    world.model.setCurrentDocument(taken.first().first().value<StyleDocument>());
    QVERIFY(!world.model.currentEdited());
}

void TestThemeModel::handsOverTheWholeThemeWhenACardIsChosen() {
    Isolated world;
    QSignalSpy spy(&world.model, &ThemeModel::chosen);
    QVERIFY(spy.isValid());

    const int row = rowCalled(world.model, QStringLiteral("Orb"));
    QVERIFY(row >= 0);

    // The words as the user has them, which a theme must leave alone.
    StyleDocument current = StyleDocument::defaults();
    QVERIFY(current.setValue(kLyrics, kFontSize, 61));
    world.model.setCurrentDocument(current);

    world.model.choose(row);

    QCOMPARE(spy.count(), 1);
    const StyleDocument handed = spy.at(0).at(0).value<StyleDocument>();

    StyleDocument expected = themeCalled(world.library, QStringLiteral("Orb"));
    for (const lw::style::StyleLayer& layer : current.layers()) {
        // The ground behind the words is set with them, and goes with them.
        QVERIFY(expected.replaceLayer(layer));
    }
    QCOMPARE(handed, expected);
    QCOMPARE(handed.value(kLyrics, kFontSize).toInt(), 61);
}

void TestThemeModel::takesTheThemeAwayAndLeavesTheWords() {
    Isolated world;
    StyleDocument current = themeCalled(world.library, QStringLiteral("Orb"));
    QVERIFY(current.setValue(kLyrics, kFontSize, 61));
    world.model.setCurrentDocument(current);

    QSignalSpy spy(&world.model, &ThemeModel::chosen);
    world.model.chooseNone();
    QCOMPARE(spy.count(), 1);

    const auto left = spy.at(0).at(0).value<StyleDocument>();
    QVERIFY(!sceneOf(left));
    QCOMPARE(left.value(kLyrics, kFontSize).toInt(), 61);

    // And no card is marked as the one in use.
    world.model.setCurrentDocument(left);
    for (int row = 0; row < world.model.rowCount(); ++row) {
        QVERIFY(!roleOf(world.model, row, ThemeModel::IsCurrentRole).toBool());
    }
}

void TestThemeModel::ignoresACardThatIsNotThere() {
    Isolated world;
    QSignalSpy spy(&world.model, &ThemeModel::chosen);
    QVERIFY(spy.isValid());

    world.model.choose(-1);
    world.model.choose(world.model.rowCount());

    QCOMPARE(spy.count(), 0);
}

void TestThemeModel::addsACardWhenTheLookIsSaved() {
    Isolated world;
    const int before = world.model.rowCount();

    world.model.setCurrentDocument(someLook());
    world.model.saveCurrentAs(QStringLiteral("Night sky"));

    QCOMPARE(world.model.rowCount(), before + 1);

    const int row = rowCalled(world.model, QStringLiteral("Night sky"));
    QVERIFY(row >= 0);
    QVERIFY(roleOf(world.model, row, ThemeModel::YoursRole).toBool());
    QVERIFY(!world.model.message().isEmpty());
}

void TestThemeModel::takesTheSavedThemeAsTheLook() {
    Isolated world;
    QSignalSpy spy(&world.model, &ThemeModel::taken);
    QVERIFY(spy.isValid());

    world.model.setCurrentDocument(someLook());
    world.model.saveCurrentAs(QStringLiteral("Night sky"));

    // The look is that theme from now on, name and all, which is what marks
    // the new card as the one in use.
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).value<StyleDocument>().name(), QStringLiteral("Night sky"));
}

void TestThemeModel::saysWhyALookCouldNotBeSaved() {
    Isolated world;
    const int before = world.model.rowCount();

    QSignalSpy spy(&world.model, &ThemeModel::taken);
    QVERIFY(spy.isValid());

    world.model.saveCurrentAs(QStringLiteral("   "));

    QVERIFY(!world.model.message().isEmpty());
    QCOMPARE(world.model.rowCount(), before);
    QCOMPARE(spy.count(), 0);
}

void TestThemeModel::offersTheNameOfTheLookForSaving() {
    Isolated world;

    StyleDocument document = someLook();
    document.setName(QStringLiteral("Night sky"));
    world.model.setCurrentDocument(document);

    // Saving over the theme being edited is a click rather than a
    // word-perfect retype.
    QCOMPARE(world.model.suggestedName(), QStringLiteral("Night sky"));
}

void TestThemeModel::bringsInAThemeFromAFile() {
    Isolated world;
    QSignalSpy spy(&world.model, &ThemeModel::taken);
    QVERIFY(spy.isValid());

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    StyleDocument sent = someLook();
    sent.setName(QStringLiteral("Handed over"));

    const QString path = QDir(elsewhere.path()).filePath(QStringLiteral("handed-over.json"));
    QVERIFY(!world.library.exportTo(path, sent, nullptr).isEmpty());

    world.model.importFile(QUrl::fromLocalFile(path));

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).value<StyleDocument>(), sent);
}

void TestThemeModel::keepsAThemeItBroughtIn() {
    Isolated world;
    const int before = world.model.rowCount();

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    StyleDocument sent = someLook();
    sent.setName(QStringLiteral("Handed over"));

    const QString path = QDir(elsewhere.path()).filePath(QStringLiteral("handed-over.json"));
    QVERIFY(!world.library.exportTo(path, sent, nullptr).isEmpty());

    world.model.importFile(QUrl::fromLocalFile(path));

    // A theme brought in once is a card from then on, rather than a file to
    // go and find again.
    QCOMPARE(world.model.rowCount(), before + 1);

    const int row = rowCalled(world.model, QStringLiteral("Handed over"));
    QVERIFY(row >= 0);
    QVERIFY(roleOf(world.model, row, ThemeModel::YoursRole).toBool());
}

void TestThemeModel::saysWhyAFileCouldNotBeBroughtIn() {
    Isolated world;
    const int before = world.model.rowCount();

    QSignalSpy spy(&world.model, &ThemeModel::taken);
    QVERIFY(spy.isValid());

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    const QString path = QDir(elsewhere.path()).filePath(QStringLiteral("not-a-theme.json"));
    QVERIFY(writeFile(path, QByteArrayLiteral("this is not a theme")));

    world.model.importFile(QUrl::fromLocalFile(path));

    QVERIFY(!world.model.message().isEmpty());
    QCOMPARE(world.model.rowCount(), before);
    QCOMPARE(spy.count(), 0);
}

void TestThemeModel::writesTheLookToAFile() {
    Isolated world;
    world.model.setCurrentDocument(someLook());

    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

    const QString path = QDir(elsewhere.path()).filePath(QStringLiteral("sent-on.json"));
    world.model.exportCurrentTo(QUrl::fromLocalFile(path));

    QVERIFY(QFile::exists(path));
    QVERIFY(!world.model.message().isEmpty());

    ThemeLibrary::Theme theme;
    QVERIFY(world.library.read(path, &theme, nullptr));
    QCOMPARE(theme.document, someLook());
}

void TestThemeModel::saysWhyItCouldNotWriteTheFile() {
    Isolated world;

    const QString path =
        QDir(world.directory.path()).filePath(QStringLiteral("nowhere/deeper/theme.json"));
    world.model.exportCurrentTo(QUrl::fromLocalFile(path));

    QVERIFY(!world.model.message().isEmpty());
    QVERIFY(!QFile::exists(path));
}

QTEST_GUILESS_MAIN(TestThemeModel)

#include "tst_theme_model.moc"
