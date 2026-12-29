#include "app/settings.h"
#include "style/style_document.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QSignalSpy>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QVariant>
#include <QVariantMap>

using lw::app::Settings;
using lw::style::StyleDocument;

namespace {

const QString kLyrics = QStringLiteral("lyrics");

// A document that differs from the defaults in one visible way, so that a
// value lost on the way through a file shows up as the default.
[[nodiscard]] StyleDocument documentWithABiggerFont() {
    StyleDocument document = StyleDocument::defaults();
    document.setName(QStringLiteral("Placeholder"));
    document.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);
    return document;
}

}  // namespace

namespace {

bool writeFile(const QString& path, const QByteArray& contents) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    return file.write(contents) == contents.size();
}

QByteArray readFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

}  // namespace

class TestSettings : public QObject {
    Q_OBJECT

private slots:
    void init();

    void startsOnTheDefaults();
    void aMissingFileIsAFirstRunNotAFailure();
    void survivesARoundTrip();
    void reportsEveryChange();
    void reportsNothingWhenSettingWhatIsAlreadySet();

    void keepsTheScreenAndItsKey();
    void keepsHowPicturesAreShared();
    void keepsWhatIsChosenAboutAScreen();
    void clampsTheOffsetToACorrection();
    void keepsMutedArtistsTidy();
    void forgetsTheLyricsSourcesOnceTurnedOff();
    void unmutesCaseInsensitively();

    void readsAFileWrittenByThisVersion();
    void survivesABrokenFile();
    void doesNotOverwriteABrokenFile();
    void readsAFileFromANewerVersionWithoutChangingIt();
    void writesTheSchemaVersion();

    void startsWithNoStyleOfItsOwn();
    void keepsTheSettingsOfWhatIsNotInUse();
    void keepsTheStyleDocumentThroughARoundTrip();
    void offersAVersionOneFilesAppearanceForTheMigration();
    void forgetsTheOldAppearanceOnceThereIsADocument();
    void readsAStyleWrittenInTheOldThemeShape();

    void keepsSettingsAwayFromTheCache();

private:
    QTemporaryDir m_directory;
    QString m_path;
};

void TestSettings::init() {
    QVERIFY(m_directory.isValid());
    m_path = QDir(m_directory.path()).filePath(QStringLiteral("settings.json"));
    QFile::remove(m_path);
}

void TestSettings::startsOnTheDefaults() {
    const Settings settings;

    QVERIFY(settings.themeName().isEmpty());
    QCOMPARE(settings.style(), StyleDocument::defaults());
    QCOMPARE(settings.manualOffsetMs(), 0);
    QVERIFY(settings.wordByWord());
    QVERIFY(settings.ignoredPlayers().isEmpty());
    QVERIFY(settings.notificationsEnabled());
    QVERIFY(settings.mutedArtists().isEmpty());
    QVERIFY(settings.lyricsVisible());
    QCOMPARE(settings.editorMode(), QStringLiteral("system"));

    // Never on by default: an application that adds itself to a login
    // uninvited is one the user has to go and find out how to remove.
    QVERIFY(!settings.startOnLogin());
    QVERIFY(!settings.firstRunComplete());
    QVERIFY(settings.checkForUpdates());
    QVERIFY(!settings.pauseBehindWindows());
    QVERIFY(settings.announcedVersion().isEmpty());
}

void TestSettings::aMissingFileIsAFirstRunNotAFailure() {
    Settings settings;

    QVERIFY(settings.load(m_path));
    QVERIFY(!settings.firstRunComplete());
    QVERIFY(!settings.isReadOnly());
}

void TestSettings::survivesARoundTrip() {
    Settings original;
    QVERIFY(original.load(m_path));

    original.setThemeName(QStringLiteral("placeholder"));
    original.setStyle(documentWithABiggerFont());
    original.setManualOffsetMs(-250);
    original.setWordByWord(false);
    original.setPlayerIgnored(QStringLiteral("Placeholder.exe"), QStringLiteral("Placeholder"), true);
    original.setPlayerIgnored(QStringLiteral("other"), QString{}, true);
    original.setPlayerIgnored(QStringLiteral("back"), QStringLiteral("Back again"), true);
    original.setPlayerIgnored(QStringLiteral("back"), QStringLiteral("Back again"), false);
    original.setPlayerIgnored(QString{}, QStringLiteral("Nobody"), true);
    original.setNotificationsEnabled(false);
    original.setMutedArtists({QStringLiteral("First Artist")});
    original.setScreenName(QStringLiteral("DISPLAY2"));
    original.setStartOnLogin(true);
    original.setCheckForUpdates(false);
    original.setPauseBehindWindows(true);
    original.setAnnouncedVersion(QStringLiteral("9.8.7"));
    original.setLyricsVisible(false);
    original.setFirstRunComplete(true);
    original.setEditorMode(QStringLiteral("light"));

    QVERIFY(original.save());

    Settings restored;
    QVERIFY(restored.load(m_path));

    QCOMPARE(restored.themeName(), QStringLiteral("placeholder"));
    QCOMPARE(restored.style(), documentWithABiggerFont());
    QCOMPARE(restored.manualOffsetMs(), -250);
    QVERIFY(!restored.wordByWord());
    QCOMPARE(restored.ignoredPlayers(),
             (QVariantMap{{QStringLiteral("Placeholder.exe"), QStringLiteral("Placeholder")},
                          {QStringLiteral("other"), QStringLiteral("other")}}));
    QVERIFY(!restored.notificationsEnabled());
    QCOMPARE(restored.mutedArtists(), QStringList({QStringLiteral("First Artist")}));
    QCOMPARE(restored.screenName(), QStringLiteral("DISPLAY2"));
    QVERIFY(restored.startOnLogin());
    QVERIFY(!restored.checkForUpdates());
    QVERIFY(restored.pauseBehindWindows());
    QCOMPARE(restored.announcedVersion(), QStringLiteral("9.8.7"));
    QVERIFY(!restored.lyricsVisible());
    QVERIFY(restored.firstRunComplete());
    QCOMPARE(restored.editorMode(), QStringLiteral("light"));

    // A mode this build does not know is the desktop's, not an error.
    restored.setEditorMode(QStringLiteral("sepia"));
    QCOMPARE(restored.editorMode(), QStringLiteral("system"));
}

void TestSettings::reportsEveryChange() {
    Settings settings;
    QSignalSpy spy(&settings, &Settings::changed);
    QVERIFY(spy.isValid());

    // The settings window has no save button, so every change has to be
    // reported as it is made.
    settings.setThemeName(QStringLiteral("placeholder"));
    settings.setStyle(documentWithABiggerFont());
    settings.setManualOffsetMs(300);

    QCOMPARE(spy.count(), 3);
}

void TestSettings::reportsNothingWhenSettingWhatIsAlreadySet() {
    Settings settings;
    settings.setStyle(documentWithABiggerFont());

    QSignalSpy spy(&settings, &Settings::changed);
    settings.setStyle(documentWithABiggerFont());
    settings.setThemeName(QString{});
    settings.setNotificationsEnabled(true);

    QCOMPARE(spy.count(), 0);
}

void TestSettings::keepsTheScreenAndItsKey() {
    Settings settings;
    QCOMPARE(settings.screenKey(), QStringLiteral("F9"));

    settings.setScreenLook(QStringLiteral("horizon"));
    // No key at all is a choice, and is not undone by the default.
    settings.setScreenKey(QString{});

    Settings again;
    again.fromJson(settings.toJson());
    QCOMPARE(again.screenLook(), QStringLiteral("horizon"));
    QCOMPARE(again.screenKey(), QString{});

    // A file from before there were screens.
    QJsonObject old = settings.toJson();
    old.remove(QStringLiteral("screens"));
    again.fromJson(old);
    QCOMPARE(again.screenLook(), QStringLiteral("belt"));
    QCOMPARE(again.screenKey(), QStringLiteral("F9"));
}

void TestSettings::keepsHowPicturesAreShared() {
    Settings settings;
    QCOMPARE(settings.shareKey(), QStringLiteral("Ctrl+F9"));
    QCOMPARE(settings.shareShape(), QStringLiteral("square"));
    QCOMPARE(settings.shareBackdrop(), QStringLiteral("album"));

    settings.setShareKey(QString{});
    settings.setShareShape(QStringLiteral("story"));
    settings.setShareBackdrop(QStringLiteral("wallpaper"));

    Settings again;
    again.fromJson(settings.toJson());
    QCOMPARE(again.shareKey(), QString{});
    QCOMPARE(again.shareShape(), QStringLiteral("story"));
    QCOMPARE(again.shareBackdrop(), QStringLiteral("wallpaper"));

    // A file from before there were any, and one with a shape there is not.
    QJsonObject other = settings.toJson();
    other.remove(QStringLiteral("sharing"));
    again.fromJson(other);
    QCOMPARE(again.shareKey(), QStringLiteral("Ctrl+F9"));
    QCOMPARE(again.shareShape(), QStringLiteral("square"));
    other.insert(QStringLiteral("sharing"),
                 QJsonObject{{QStringLiteral("shape"), QStringLiteral("round")},
                             {QStringLiteral("backdrop"), QStringLiteral("fire")}});
    again.fromJson(other);
    QCOMPARE(again.shareShape(), QStringLiteral("square"));
    QCOMPARE(again.shareBackdrop(), QStringLiteral("album"));
}

void TestSettings::keepsWhatIsChosenAboutAScreen() {
    const QString blocks = QStringLiteral("blocks");
    const auto chosen = [&](const Settings& from) { return from.screenOptions().value(blocks).toMap(); };

    Settings settings;
    QVERIFY(settings.screenOptions().isEmpty());

    QSignalSpy spy(&settings, &Settings::changed);
    settings.setScreenOption(blocks, QStringLiteral("lyrics"), QColor(255, 210, 31, 80));
    settings.setScreenOption(blocks, QStringLiteral("swap"), false);
    QCOMPARE(spy.count(), 2);
    // The same again is no change, and what is neither a colour nor a yes or no is
    // not taken.
    settings.setScreenOption(blocks, QStringLiteral("swap"), false);
    settings.setScreenOption(blocks, QStringLiteral("background"), QStringLiteral("a nice one"));
    settings.setScreenOption(QString{}, QStringLiteral("swap"), true);
    QCOMPARE(spy.count(), 2);
    // Whatever the album has is a choice as well, and one can be taken back.
    const QString ink = QStringLiteral("ink");
    settings.setScreenOption(ink, QStringLiteral("clock"), QStringLiteral("album"));
    settings.setScreenOption(ink, QStringLiteral("lyrics"), QStringLiteral("#0a8f4e"));
    settings.unsetScreenOption(ink, QStringLiteral("lyrics"));
    settings.unsetScreenOption(ink, QStringLiteral("lyrics"));
    QCOMPARE(spy.count(), 5);
    QCOMPARE(settings.screenOptions().value(ink).toMap(),
             QVariantMap({{QStringLiteral("clock"), QStringLiteral("album")}}));

    Settings again;
    again.fromJson(settings.toJson());
    QCOMPARE(again.screenOptions(), settings.screenOptions());

    // With the last of them the screen is as it comes.
    settings.unsetScreenOption(ink, QStringLiteral("clock"));
    QVERIFY(!settings.screenOptions().contains(ink));
    // There is nothing behind a screen for a colour to let through.
    QCOMPARE(chosen(again).value(QStringLiteral("lyrics")).toString(), QStringLiteral("#ffd21f"));
    QCOMPARE(chosen(again).value(QStringLiteral("swap")), QVariant(false));
    QVERIFY(!chosen(again).contains(QStringLiteral("background")));

    // A file somebody has been at.
    QJsonObject spoilt = settings.toJson();
    spoilt.insert(QStringLiteral("screens"),
                  QJsonObject{{QStringLiteral("options"),
                               QJsonObject{{blocks, QJsonObject{{QStringLiteral("lyrics"), 7},
                                                                {QStringLiteral("swap"), true}}},
                                           {QStringLiteral("chant"), QStringLiteral("red")}}}});
    again.fromJson(spoilt);
    QCOMPARE(again.screenOptions().size(), 1);
    QCOMPARE(chosen(again), QVariantMap({{QStringLiteral("swap"), true}}));

    settings.setScreenOption(QStringLiteral("chant"), QStringLiteral("swap"), false);
    settings.resetScreenColours(blocks);
    QVERIFY(chosen(settings).isEmpty());
    QCOMPARE(settings.screenOptions().size(), 1);

    // Which of its looks a screen has is a word, and none of its colours.
    const QString belt = QStringLiteral("belt");
    const QString look = QStringLiteral("look");
    settings.setScreenOption(belt, look, QStringLiteral("record"));
    settings.setScreenOption(belt, QStringLiteral("band"), QStringLiteral("#ffd21f"));
    for (const QVariant& odd : {QVariant(QStringLiteral("../record")), QVariant(QString{}), QVariant(true), QVariant(7)}) {
        settings.setScreenOption(belt, look, odd);
    }
    settings.setScreenOption(belt, QStringLiteral("stripes"), QStringLiteral("record"));
    settings.resetScreenColours(belt);
    QCOMPARE(settings.screenOptions().value(belt).toMap(), QVariantMap({{look, QStringLiteral("record")}}));
    again.fromJson(settings.toJson());
    QCOMPARE(again.screenOptions(), settings.screenOptions());

    // So is the set of colours of one that comes in sets, which goes with its colours.
    const QString statue = QStringLiteral("statue");
    const QString colours = QStringLiteral("colours");
    settings.setScreenOption(statue, colours, QStringLiteral("vase"));
    settings.setScreenOption(statue, colours, QStringLiteral("#ffd21f"));
    settings.setScreenOption(statue, look, QStringLiteral("turn"));
    QCOMPARE(settings.screenOptions().value(statue).toMap(),
             QVariantMap({{colours, QStringLiteral("vase")}, {look, QStringLiteral("turn")}}));
    again.fromJson(settings.toJson());
    QCOMPARE(again.screenOptions(), settings.screenOptions());
    settings.resetScreenColours(statue);
    QCOMPARE(settings.screenOptions().value(statue).toMap(), QVariantMap({{look, QStringLiteral("turn")}}));

    // Nor does going by the line go with them.
    const QString words = QStringLiteral("words");
    settings.setScreenOption(statue, words, false);
    settings.setScreenOption(statue, colours, QStringLiteral("vase"));
    settings.resetScreenColours(statue);
    QCOMPARE(settings.screenOptions().value(statue).toMap(),
             QVariantMap({{look, QStringLiteral("turn")}, {words, false}}));
    again.fromJson(settings.toJson());
    QCOMPARE(again.screenOptions(), settings.screenOptions());
}

void TestSettings::clampsTheOffsetToACorrection() {
    Settings settings;

    // Beyond a few seconds an offset stops being a correction and starts
    // being a different song.
    settings.setManualOffsetMs(99999999);
    QCOMPARE(settings.manualOffsetMs(), 10000);
    settings.setManualOffsetMs(-99999999);
    QCOMPARE(settings.manualOffsetMs(), -10000);
}

void TestSettings::keepsMutedArtistsTidy() {
    Settings settings;
    settings.setMutedArtists({QStringLiteral("  First Artist  "),
                              QStringLiteral("first artist"),
                              QString{},
                              QStringLiteral("Second Artist")});

    QCOMPARE(settings.mutedArtists(),
             QStringList({QStringLiteral("First Artist"), QStringLiteral("Second Artist")}));

    settings.muteArtist(QStringLiteral("FIRST ARTIST"));
    QCOMPARE(settings.mutedArtists().size(), 2);
}

void TestSettings::unmutesCaseInsensitively() {
    Settings settings;
    settings.setMutedArtists({QStringLiteral("First Artist")});

    settings.unmuteArtist(QStringLiteral("  first artist "));
    QVERIFY(settings.mutedArtists().isEmpty());
}

void TestSettings::forgetsTheLyricsSourcesOnceTurnedOff() {
    // An earlier version had a switch for each source, and a box for the one
    // player to follow. With them gone nobody could turn one back on, so what
    // they said no longer counts.
    QVERIFY(writeFile(m_path,
                      QByteArrayLiteral(R"({"schemaVersion":2,"sources":{)"
                                        R"("preferredPlayer":"placeholder",)"
                                        R"("disabledLyricsSources":["lrclib"]}})")));

    Settings settings;
    QVERIFY(settings.load(m_path));
    QVERIFY(settings.ignoredPlayers().isEmpty());
    QVERIFY(settings.save());

    const QJsonObject sources = QJsonDocument::fromJson(readFile(m_path))
                                    .object()
                                    .value(QStringLiteral("sources"))
                                    .toObject();
    QCOMPARE(sources.keys(), QStringList({QStringLiteral("ignoredPlayers")}));
}

void TestSettings::readsAFileWrittenByThisVersion() {
    const QByteArray contents =
        QByteArrayLiteral(R"({"schemaVersion":2,"appearance":{"theme":"placeholder"},)"
                          R"("style":{"schemaVersion":1,"name":"Placeholder","layers":[)"
                          R"({"id":"background","type":"background","properties":{}},)"
                          R"({"id":"lyrics","type":"lyrics","properties":{"fontSizePx":52}}]},)"
                          R"("sync":{"manualOffsetMs":500},"general":{"startOnLogin":true}})");
    QVERIFY(writeFile(m_path, contents));

    Settings settings;
    QVERIFY(settings.load(m_path));
    QVERIFY(!settings.isReadOnly());
    QCOMPARE(settings.themeName(), QStringLiteral("placeholder"));
    QVERIFY(settings.hasStyle());
    QCOMPARE(settings.style(), documentWithABiggerFont());
    QCOMPARE(settings.manualOffsetMs(), 500);
    QVERIFY(settings.startOnLogin());

    // Sections the file never mentioned keep their defaults.
    QVERIFY(settings.notificationsEnabled());
}

void TestSettings::survivesABrokenFile() {
    QVERIFY(writeFile(m_path, QByteArrayLiteral(R"({"schemaVersion": 1, "appearance")")));

    Settings settings;
    QVERIFY(!settings.load(m_path));

    // Unusable settings are not a reason to start without any.
    QCOMPARE(settings.style(), StyleDocument::defaults());
    QVERIFY(settings.notificationsEnabled());
}

void TestSettings::doesNotOverwriteABrokenFile() {
    const QByteArray broken = QByteArrayLiteral(R"({"schemaVersion": 1, "appearance")");
    QVERIFY(writeFile(m_path, broken));

    Settings settings;
    QVERIFY(!settings.load(m_path));

    settings.setStyle(documentWithABiggerFont());
    QVERIFY(!settings.save());

    // Kept as it is, so it can be looked at rather than replaced by defaults
    // behind the user's back.
    QCOMPARE(readFile(m_path), broken);
}

void TestSettings::readsAFileFromANewerVersionWithoutChangingIt() {
    const QByteArray newer =
        QByteArrayLiteral(R"({"schemaVersion":99,"appearance":{"theme":"placeholder"},)"
                          R"("somethingNew":{"value":true}})");
    QVERIFY(writeFile(m_path, newer));

    Settings settings;
    QVERIFY(settings.load(m_path));

    // What can be read is read.
    QCOMPARE(settings.themeName(), QStringLiteral("placeholder"));

    // But writing would quietly discard whatever this build cannot read,
    // which is what a user who went back a version would least expect.
    QVERIFY(settings.isReadOnly());
    settings.setStyle(documentWithABiggerFont());
    QVERIFY(!settings.save());
    QCOMPARE(readFile(m_path), newer);
}

void TestSettings::writesTheSchemaVersion() {
    Settings settings;
    QVERIFY(settings.load(m_path));
    QVERIFY(settings.save());

    const QJsonObject written = QJsonDocument::fromJson(readFile(m_path)).object();
    QCOMPARE(written.value(QStringLiteral("schemaVersion")).toInt(), Settings::kSchemaVersion);
}

void TestSettings::startsWithNoStyleOfItsOwn() {
    Settings settings;
    QVERIFY(settings.load(m_path));

    // A first run has no document yet. Saying so is what sends the
    // application off to build the first one out of the theme it finds, which
    // is the only thing that can: the theme is a file, and nothing here knows
    // where the files are.
    QVERIFY(!settings.hasStyle());
    QCOMPARE(settings.style(), StyleDocument::defaults());
}

void TestSettings::keepsTheSettingsOfWhatIsNotInUse() {
    lw::style::StyleDocument rail = lw::style::StyleDocument::defaults();
    QVERIFY(rail.setValue(QStringLiteral("lyrics"), QStringLiteral("durationMs"), 900));

    Settings settings;
    settings.setKeptStyles({{QStringLiteral("lyricStyle/rail"), rail}});

    Settings read;
    read.fromJson(settings.toJson());
    QCOMPARE(read.keptStyles(), settings.keptStyles());
    QCOMPARE(read.keptStyles().size(), 1);
}

void TestSettings::keepsTheStyleDocumentThroughARoundTrip() {
    Settings original;
    QVERIFY(original.load(m_path));
    original.setStyle(documentWithABiggerFont());
    QVERIFY(original.save());

    Settings restored;
    QVERIFY(restored.load(m_path));

    QVERIFY(restored.hasStyle());
    QCOMPARE(restored.style(), documentWithABiggerFont());
    QCOMPARE(restored.style().name(), QStringLiteral("Placeholder"));
}

void TestSettings::offersAVersionOneFilesAppearanceForTheMigration() {
    const QByteArray version1 = QByteArrayLiteral(
        R"({"schemaVersion":1,"appearance":{"theme":"placeholder","fontSizePx":60,)"
        R"("horizontalAlignment":"right","linesAbove":2,"linesBelow":0},)"
        R"("sync":{"manualOffsetMs":500}})");
    QVERIFY(writeFile(m_path, version1));

    Settings settings;
    QVERIFY(settings.load(m_path));

    // Version 1 kept the look in five appearance settings. They are handed
    // over whole rather than read here, because what they mean in a document
    // depends on the theme they were adjustments to.
    QVERIFY(!settings.hasStyle());
    QCOMPARE(settings.themeName(), QStringLiteral("placeholder"));

    const QJsonObject appearance = settings.legacyAppearance();
    QCOMPARE(appearance.value(QStringLiteral("fontSizePx")).toInt(), 60);
    QCOMPARE(appearance.value(QStringLiteral("horizontalAlignment")).toString(),
             QStringLiteral("right"));
    QCOMPARE(appearance.value(QStringLiteral("linesAbove")).toInt(), 2);

    // Everything that was not about the look is read as it always was.
    QCOMPARE(settings.manualOffsetMs(), 500);
    QVERIFY(!settings.isReadOnly());
}

void TestSettings::forgetsTheOldAppearanceOnceThereIsADocument() {
    const QByteArray version1 =
        QByteArrayLiteral(R"({"schemaVersion":1,"appearance":{"fontSizePx":60}})");
    QVERIFY(writeFile(m_path, version1));

    Settings settings;
    QVERIFY(settings.load(m_path));
    QVERIFY(!settings.legacyAppearance().isEmpty());

    settings.setStyle(documentWithABiggerFont());

    // Applied once. A second application would overwrite whatever the user
    // has since chosen in the editor with what they chose before the move.
    QVERIFY(settings.hasStyle());
    QVERIFY(settings.legacyAppearance().isEmpty());
}

void TestSettings::readsAStyleWrittenInTheOldThemeShape() {
    const QByteArray contents = QByteArrayLiteral(
        R"({"schemaVersion":2,"style":{"name":"Placeholder","font":{"sizePx":52}}})");
    QVERIFY(writeFile(m_path, contents));

    Settings settings;
    QVERIFY(settings.load(m_path));

    // Either shape is read, so a document hand-edited into the old sections
    // still works rather than silently going back to the defaults.
    QVERIFY(settings.hasStyle());
    QCOMPARE(settings.style(), documentWithABiggerFont());
}

void TestSettings::keepsSettingsAwayFromTheCache() {
    const QString path = Settings::defaultPath();

    // The cache is disposable and can be emptied at any time; nothing in
    // settings may be lost when it is.
    QVERIFY(!path.isEmpty());
    QVERIFY(path.endsWith(QStringLiteral("settings.json")));
    QVERIFY(!path.contains(QStringLiteral("cache"), Qt::CaseInsensitive));
}

QTEST_GUILESS_MAIN(TestSettings)

#include "tst_settings.moc"
