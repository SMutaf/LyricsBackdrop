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
    void marksNothingOnceTheLookHasBeenChanged();

    void handsOverTheWholeThemeWhenACardIsChosen();
    void ignoresACardThatIsNotThere();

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

    QCOMPARE(world.model.rowCount(), static_cast<int>(world.library.themes().size()));
    QVERIFY(world.model.rowCount() > 0);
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

    const int mine = rowCalled(world.model, QStringLiteral("Mine"));
    QVERIFY(mine >= 0);
    QVERIFY(roleOf(world.model, mine, ThemeModel::YoursRole).toBool());

    // The heading each card sits under comes from the model, because the
    // list has to be grouped by something it offers.
    const QString ours = roleOf(world.model, mine, ThemeModel::SectionRole).toString();
    const QString theirs = roleOf(world.model, 0, ThemeModel::SectionRole).toString();
    QVERIFY(ours != theirs);
}

void TestThemeModel::givesEachCardTheLookItDraws() {
    const Isolated world;
    const QList<ThemeLibrary::Theme> themes = world.library.themes();

    for (int row = 0; row < world.model.rowCount(); ++row) {
        auto* look = qobject_cast<StyleModel*>(
            roleOf(world.model, row, ThemeModel::LookRole).value<QObject*>());

        // A card is the real view drawing this document, so the document it
        // is handed has to be this theme and no other.
        QVERIFY(look != nullptr);
        QCOMPARE(look->document(), themes.at(row).document);
    }
}

void TestThemeModel::marksTheCardTheLookCameFrom() {
    Isolated world;
    const int row = rowCalled(world.model, QStringLiteral("Cinema"));
    QVERIFY(row >= 0);

    auto* look =
        qobject_cast<StyleModel*>(roleOf(world.model, row, ThemeModel::LookRole).value<QObject*>());
    QVERIFY(look != nullptr);

    world.model.setCurrentDocument(look->document());

    for (int each = 0; each < world.model.rowCount(); ++each) {
        QCOMPARE(roleOf(world.model, each, ThemeModel::IsCurrentRole).toBool(), each == row);
    }
}

void TestThemeModel::marksNothingOnceTheLookHasBeenChanged() {
    Isolated world;
    const int row = rowCalled(world.model, QStringLiteral("Cinema"));
    QVERIFY(row >= 0);

    auto* look =
        qobject_cast<StyleModel*>(roleOf(world.model, row, ThemeModel::LookRole).value<QObject*>());
    QVERIFY(look != nullptr);

    StyleDocument edited = look->document();
    QVERIFY(edited.setValue(kLyrics, kFontSize, 61));
    world.model.setCurrentDocument(edited);

    // The mark says the look is that theme, not that it started as it.
    for (int each = 0; each < world.model.rowCount(); ++each) {
        QVERIFY(!roleOf(world.model, each, ThemeModel::IsCurrentRole).toBool());
    }
}

void TestThemeModel::handsOverTheWholeThemeWhenACardIsChosen() {
    Isolated world;
    QSignalSpy spy(&world.model, &ThemeModel::chosen);
    QVERIFY(spy.isValid());

    const int row = rowCalled(world.model, QStringLiteral("Sidebar"));
    QVERIFY(row >= 0);

    world.model.choose(row);

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).value<StyleDocument>(), world.library.themes().at(row).document);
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
    QSignalSpy spy(&world.model, &ThemeModel::chosen);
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

    QSignalSpy spy(&world.model, &ThemeModel::chosen);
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
    QSignalSpy spy(&world.model, &ThemeModel::chosen);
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

    QSignalSpy spy(&world.model, &ThemeModel::chosen);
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
