#include "app/settings.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QSignalSpy>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>

using lw::app::Settings;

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

    void clampsValuesOutOfRange_data();
    void clampsValuesOutOfRange();
    void refusesAnUnknownAlignment();
    void keepsMutedArtistsTidy();
    void everyLyricsSourceStartsOn();
    void turnsALyricsSourceOffAndOnAgain();
    void aSourceNobodyMentionedIsOn();
    void keepsTheDisabledSourceListTidy();
    void reportsNothingWhenASourceIsAlreadyInThatState();
    void unmutesCaseInsensitively();

    void readsAFileWrittenByThisVersion();
    void survivesABrokenFile();
    void doesNotOverwriteABrokenFile();
    void readsAFileFromANewerVersionWithoutChangingIt();
    void writesTheSchemaVersion();

    void offersOnlyWhatTheUserSetAsThemeOverrides();
    void offersNoOverridesWhenNothingWasSet();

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
    QCOMPARE(settings.fontSizePx(), 0);
    QCOMPARE(settings.manualOffsetMs(), 0);
    QVERIFY(settings.preferredPlayer().isEmpty());
    QVERIFY(settings.notificationsEnabled());
    QVERIFY(settings.mutedArtists().isEmpty());
    QVERIFY(settings.lyricsVisible());

    // Never on by default: an application that adds itself to a login
    // uninvited is one the user has to go and find out how to remove.
    QVERIFY(!settings.startOnLogin());
    QVERIFY(!settings.firstRunComplete());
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
    original.setFontSizePx(48);
    original.setHorizontalAlignment(QStringLiteral("left"));
    original.setLinesAbove(1);
    original.setLinesBelow(6);
    original.setManualOffsetMs(-250);
    original.setPreferredPlayer(QStringLiteral("org.mpris.MediaPlayer2.placeholder"));
    original.setLyricsSourceEnabled(QStringLiteral("netease"), false);
    original.setNotificationsEnabled(false);
    original.setMutedArtists({QStringLiteral("First Artist")});
    original.setScreenName(QStringLiteral("DISPLAY2"));
    original.setStartOnLogin(true);
    original.setLyricsVisible(false);
    original.setFirstRunComplete(true);

    QVERIFY(original.save());

    Settings restored;
    QVERIFY(restored.load(m_path));

    QCOMPARE(restored.themeName(), QStringLiteral("placeholder"));
    QCOMPARE(restored.fontSizePx(), 48);
    QCOMPARE(restored.horizontalAlignment(), QStringLiteral("left"));
    QCOMPARE(restored.linesAbove(), 1);
    QCOMPARE(restored.linesBelow(), 6);
    QCOMPARE(restored.manualOffsetMs(), -250);
    QCOMPARE(restored.preferredPlayer(), QStringLiteral("org.mpris.MediaPlayer2.placeholder"));
    QVERIFY(!restored.isLyricsSourceEnabled(QStringLiteral("netease")));
    QVERIFY(restored.isLyricsSourceEnabled(QStringLiteral("lrclib")));
    QVERIFY(!restored.notificationsEnabled());
    QCOMPARE(restored.mutedArtists(), QStringList({QStringLiteral("First Artist")}));
    QCOMPARE(restored.screenName(), QStringLiteral("DISPLAY2"));
    QVERIFY(restored.startOnLogin());
    QVERIFY(!restored.lyricsVisible());
    QVERIFY(restored.firstRunComplete());
}

void TestSettings::reportsEveryChange() {
    Settings settings;
    QSignalSpy spy(&settings, &Settings::changed);
    QVERIFY(spy.isValid());

    // The settings window has no save button, so every change has to be
    // reported as it is made.
    settings.setThemeName(QStringLiteral("placeholder"));
    settings.setFontSizePx(48);
    settings.setManualOffsetMs(300);

    QCOMPARE(spy.count(), 3);
}

void TestSettings::reportsNothingWhenSettingWhatIsAlreadySet() {
    Settings settings;
    settings.setFontSizePx(48);

    QSignalSpy spy(&settings, &Settings::changed);
    settings.setFontSizePx(48);
    settings.setThemeName(QString{});
    settings.setNotificationsEnabled(true);

    QCOMPARE(spy.count(), 0);
}

void TestSettings::clampsValuesOutOfRange_data() {
    QTest::addColumn<int>("fontSize");
    QTest::addColumn<int>("expectedFontSize");

    QTest::newRow("far too large") << 100000 << 400;
    QTest::newRow("negative") << -20 << 0;
    QTest::newRow("in range") << 48 << 48;
}

void TestSettings::clampsValuesOutOfRange() {
    QFETCH(int, fontSize);
    QFETCH(int, expectedFontSize);

    Settings settings;
    settings.setFontSizePx(fontSize);
    QCOMPARE(settings.fontSizePx(), expectedFontSize);

    // Beyond a few seconds an offset stops being a correction and starts
    // being a different song.
    settings.setManualOffsetMs(99999999);
    QCOMPARE(settings.manualOffsetMs(), 10000);
    settings.setManualOffsetMs(-99999999);
    QCOMPARE(settings.manualOffsetMs(), -10000);
}

void TestSettings::refusesAnUnknownAlignment() {
    Settings settings;
    settings.setHorizontalAlignment(QStringLiteral("left"));
    settings.setHorizontalAlignment(QStringLiteral("diagonal"));

    // Empty means the theme decides, which is the right fallback for a value
    // nothing can draw.
    QVERIFY(settings.horizontalAlignment().isEmpty());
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

void TestSettings::everyLyricsSourceStartsOn() {
    Settings settings;

    QVERIFY(settings.isLyricsSourceEnabled(QStringLiteral("lrclib")));
    QVERIFY(settings.isLyricsSourceEnabled(QStringLiteral("netease")));
    QVERIFY(settings.disabledLyricsSources().isEmpty());
}

void TestSettings::turnsALyricsSourceOffAndOnAgain() {
    Settings settings;

    settings.setLyricsSourceEnabled(QStringLiteral("netease"), false);
    QVERIFY(!settings.isLyricsSourceEnabled(QStringLiteral("netease")));
    QVERIFY(settings.isLyricsSourceEnabled(QStringLiteral("lrclib")));

    settings.setLyricsSourceEnabled(QStringLiteral("netease"), true);
    QVERIFY(settings.isLyricsSourceEnabled(QStringLiteral("netease")));
    QVERIFY(settings.disabledLyricsSources().isEmpty());
}

void TestSettings::aSourceNobodyMentionedIsOn() {
    Settings settings;
    settings.setDisabledLyricsSources({QStringLiteral("netease")});

    // Which sources are off is what gets stored, so a source added in a
    // later version arrives switched on rather than missing from everybody's
    // settings file and therefore silently unused.
    QVERIFY(settings.isLyricsSourceEnabled(QStringLiteral("some-later-source")));
}

void TestSettings::keepsTheDisabledSourceListTidy() {
    Settings settings;
    settings.setDisabledLyricsSources({QStringLiteral("netease"),
                                       QStringLiteral("  netease  "),
                                       QStringLiteral("NETEASE"),
                                       QString{}});

    QCOMPARE(settings.disabledLyricsSources(), QStringList({QStringLiteral("netease")}));
    QVERIFY(!settings.isLyricsSourceEnabled(QStringLiteral("NetEase")));
}

void TestSettings::reportsNothingWhenASourceIsAlreadyInThatState() {
    Settings settings;
    QSignalSpy spy(&settings, &Settings::changed);
    QVERIFY(spy.isValid());

    settings.setLyricsSourceEnabled(QStringLiteral("netease"), true);
    QCOMPARE(spy.count(), 0);

    settings.setLyricsSourceEnabled(QStringLiteral("netease"), false);
    QCOMPARE(spy.count(), 1);

    settings.setLyricsSourceEnabled(QStringLiteral("netease"), false);
    QCOMPARE(spy.count(), 1);
}

void TestSettings::readsAFileWrittenByThisVersion() {
    const QByteArray contents = QByteArrayLiteral(
        R"({"schemaVersion":1,"appearance":{"theme":"placeholder","fontSizePx":40},)"
        R"("sync":{"manualOffsetMs":500},"general":{"startOnLogin":true}})");
    QVERIFY(writeFile(m_path, contents));

    Settings settings;
    QVERIFY(settings.load(m_path));
    QVERIFY(!settings.isReadOnly());
    QCOMPARE(settings.themeName(), QStringLiteral("placeholder"));
    QCOMPARE(settings.fontSizePx(), 40);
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
    QCOMPARE(settings.fontSizePx(), 0);
    QVERIFY(settings.notificationsEnabled());
}

void TestSettings::doesNotOverwriteABrokenFile() {
    const QByteArray broken = QByteArrayLiteral(R"({"schemaVersion": 1, "appearance")");
    QVERIFY(writeFile(m_path, broken));

    Settings settings;
    QVERIFY(!settings.load(m_path));

    settings.setFontSizePx(48);
    QVERIFY(!settings.save());

    // Kept as it is, so it can be looked at rather than replaced by defaults
    // behind the user's back.
    QCOMPARE(readFile(m_path), broken);
}

void TestSettings::readsAFileFromANewerVersionWithoutChangingIt() {
    const QByteArray newer =
        QByteArrayLiteral(R"({"schemaVersion":99,"appearance":{"fontSizePx":60},)"
                          R"("somethingNew":{"value":true}})");
    QVERIFY(writeFile(m_path, newer));

    Settings settings;
    QVERIFY(settings.load(m_path));

    // What can be read is read.
    QCOMPARE(settings.fontSizePx(), 60);

    // But writing would quietly discard whatever this build cannot read,
    // which is what a user who went back a version would least expect.
    QVERIFY(settings.isReadOnly());
    settings.setFontSizePx(20);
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

void TestSettings::offersOnlyWhatTheUserSetAsThemeOverrides() {
    Settings settings;
    settings.setFontSizePx(48);
    settings.setLinesAbove(2);

    const QJsonObject overrides = settings.themeOverrides();
    QCOMPARE(
        overrides.value(QStringLiteral("font")).toObject().value(QStringLiteral("sizePx")).toInt(),
        48);

    const QJsonObject layout = overrides.value(QStringLiteral("layout")).toObject();
    QCOMPARE(layout.value(QStringLiteral("linesAbove")).toInt(), 2);

    // Untouched settings are absent, so the theme's own values survive the
    // merge rather than being replaced by zeroes.
    QVERIFY(!layout.contains(QStringLiteral("linesBelow")));
    QVERIFY(!layout.contains(QStringLiteral("horizontalAlignment")));
}

void TestSettings::offersNoOverridesWhenNothingWasSet() {
    const Settings settings;
    QVERIFY(settings.themeOverrides().isEmpty());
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
