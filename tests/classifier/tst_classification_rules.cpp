#include "classifier/classification_rules.h"
#include "classifier/content_class.h"
#include "core/track_info.h"

#include <QObject>
#include <QTest>

using namespace lw;
using classifier::ContentClass;

namespace {

core::TrackInfo makeTrack(const QString& title,
                          const QString& artist = {},
                          const QString& album = {},
                          qint64 durationMs = 0,
                          const QString& sourceApp = {}) {
    core::TrackInfo track;
    track.title = title;
    track.artist = artist;
    track.album = album;
    track.durationMs = durationMs;
    track.sourceApp = sourceApp;
    return track;
}

constexpr qint64 kThreeMinutesMs = 3 * 60 * 1000;

}  // namespace

class TestClassificationRules : public QObject {
    Q_OBJECT

private slots:
    void recognisesMusicApps_data();
    void recognisesMusicApps();

    void recognisesBrowsers_data();
    void recognisesBrowsers();

    void recognisesVideoMarkers_data();
    void recognisesVideoMarkers();

    void classifies_data();
    void classifies();

    void aMusicAppSettlesItWithoutWeighingAnything();
    void aDecisiveSignalOverrulesTheLength_data();
    void aDecisiveSignalOverrulesTheLength();
    void nothingPlayingIsNotMusic();
    void anUnknownPlayerIsJudgedLikeABrowser();
    void scoreExplainsTheVerdict();
};

void TestClassificationRules::recognisesMusicApps_data() {
    QTest::addColumn<QString>("sourceApp");
    QTest::addColumn<bool>("expected");

    QTest::newRow("spotify windows") << QStringLiteral("Spotify.exe") << true;
    QTest::newRow("spotify bundle") << QStringLiteral("com.squirrel.Spotify.Spotify") << true;
    QTest::newRow("spotify linux") << QStringLiteral("Spotify") << true;
    QTest::newRow("youtube music desktop") << QStringLiteral("YouTube Music") << true;
    QTest::newRow("ytmdesktop") << QStringLiteral("ytmdesktop") << true;
    QTest::newRow("tidal") << QStringLiteral("TIDAL.exe") << true;
    QTest::newRow("foobar") << QStringLiteral("foobar2000.exe") << true;
    QTest::newRow("rhythmbox") << QStringLiteral("Rhythmbox") << true;

    QTest::newRow("chrome") << QStringLiteral("chrome.exe") << false;
    QTest::newRow("vlc plays anything") << QStringLiteral("vlc") << false;
    QTest::newRow("mpv plays anything") << QStringLiteral("mpv") << false;
    QTest::newRow("empty") << QString{} << false;
}

void TestClassificationRules::recognisesMusicApps() {
    QFETCH(QString, sourceApp);
    QFETCH(bool, expected);

    QCOMPARE(classifier::isKnownMusicApp(sourceApp), expected);
}

void TestClassificationRules::recognisesBrowsers_data() {
    QTest::addColumn<QString>("sourceApp");
    QTest::addColumn<bool>("expected");

    QTest::newRow("chrome") << QStringLiteral("chrome.exe") << true;
    QTest::newRow("edge") << QStringLiteral("msedge.exe") << true;
    QTest::newRow("firefox") << QStringLiteral("Mozilla Firefox") << true;
    QTest::newRow("chromium") << QStringLiteral("Chromium") << true;
    QTest::newRow("brave") << QStringLiteral("Brave-browser") << true;

    QTest::newRow("spotify") << QStringLiteral("Spotify") << false;
    QTest::newRow("empty") << QString{} << false;
}

void TestClassificationRules::recognisesBrowsers() {
    QFETCH(QString, sourceApp);
    QFETCH(bool, expected);

    QCOMPARE(classifier::isBrowser(sourceApp), expected);
}

void TestClassificationRules::recognisesVideoMarkers_data() {
    QTest::addColumn<QString>("title");
    QTest::addColumn<bool>("expected");

    QTest::newRow("official video") << QStringLiteral("First Song (Official Video)") << true;
    QTest::newRow("official audio") << QStringLiteral("First Song [Official Audio]") << true;
    QTest::newRow("lyric video") << QStringLiteral("First Song - Lyric Video") << true;
    QTest::newRow("lowercase") << QStringLiteral("first song (official music video)") << true;

    QTest::newRow("plain") << QStringLiteral("First Song") << false;
    QTest::newRow("unrelated video") << QStringLiteral("How to replace a bicycle tyre") << false;
    QTest::newRow("empty") << QString{} << false;
}

void TestClassificationRules::recognisesVideoMarkers() {
    QFETCH(QString, title);
    QFETCH(bool, expected);

    QCOMPARE(classifier::hasVideoMarker(title), expected);
}

void TestClassificationRules::classifies_data() {
    QTest::addColumn<core::TrackInfo>("track");
    QTest::addColumn<ContentClass>("expected");

    const QString browser = QStringLiteral("chrome.exe");

    QTest::newRow("spotify") << makeTrack(QStringLiteral("First Song"),
                                          QStringLiteral("First Artist"),
                                          {},
                                          kThreeMinutesMs,
                                          QStringLiteral("Spotify.exe"))
                             << ContentClass::Music;

    // Even a player that only plays music gets no help from its metadata, and
    // needs none.
    QTest::newRow("spotify without metadata")
        << makeTrack(QStringLiteral("First Song"), {}, {}, 0, QStringLiteral("Spotify.exe"))
        << ContentClass::Music;

    QTest::newRow("vevo channel in a browser")
        << makeTrack(QStringLiteral("First Artist - First Song (Official Video)"),
                     QStringLiteral("First ArtistVEVO"),
                     {},
                     kThreeMinutesMs,
                     browser)
        << ContentClass::Music;

    QTest::newRow("topic channel in a browser") << makeTrack(QStringLiteral("First Song"),
                                                             QStringLiteral("First Artist - Topic"),
                                                             {},
                                                             kThreeMinutesMs,
                                                             browser)
                                                << ContentClass::Music;

    QTest::newRow("album present in a browser") << makeTrack(QStringLiteral("First Song"),
                                                             QStringLiteral("First Artist"),
                                                             QStringLiteral("Placeholder Album"),
                                                             kThreeMinutesMs,
                                                             browser)
                                                << ContentClass::Music;

    // A video of about song length with an artist field tells us very little:
    // browsers fill the artist in with the channel name for everything.
    QTest::newRow("plausible but unremarkable video") << makeTrack(QStringLiteral("First Song"),
                                                                   QStringLiteral("Some Channel"),
                                                                   {},
                                                                   kThreeMinutesMs,
                                                                   browser)
                                                      << ContentClass::Uncertain;

    QTest::newRow("no duration and nothing else")
        << makeTrack(QStringLiteral("First Song"), QStringLiteral("Some Channel"), {}, 0, browser)
        << ContentClass::Uncertain;

    QTest::newRow("ten minute video") << makeTrack(QStringLiteral("Replacing a bicycle tyre"),
                                                   QStringLiteral("Some Channel"),
                                                   {},
                                                   10 * 60 * 1000,
                                                   browser)
                                      << ContentClass::NotMusic;

    QTest::newRow("hour long podcast") << makeTrack(QStringLiteral("Episode 42"),
                                                    QStringLiteral("Some Channel"),
                                                    {},
                                                    60 * 60 * 1000,
                                                    browser)
                                       << ContentClass::NotMusic;

    QTest::newRow("thirty second clip") << makeTrack(QStringLiteral("A short clip"),
                                                     QStringLiteral("Some Channel"),
                                                     {},
                                                     30 * 1000,
                                                     browser)
                                        << ContentClass::NotMusic;

    // A full album upload is long, but everything else about it says music.
    QTest::newRow("album upload with a channel artist")
        << makeTrack(QStringLiteral("First Album (Full Album)"),
                     QStringLiteral("First Artist - Topic"),
                     QStringLiteral("First Album"),
                     45 * 60 * 1000,
                     browser)
        << ContentClass::Music;

    // A twenty minute music video is unusual but still music, and the marker
    // says so outright.
    QTest::newRow("long video with an official marker")
        << makeTrack(QStringLiteral("First Song (Official Video)"),
                     QStringLiteral("Some Channel"),
                     {},
                     20 * 60 * 1000,
                     browser)
        << ContentClass::Music;
}

void TestClassificationRules::classifies() {
    QFETCH(core::TrackInfo, track);
    QFETCH(ContentClass, expected);

    QCOMPARE(classifier::classifyByRules(track), expected);
}

void TestClassificationRules::aMusicAppSettlesItWithoutWeighingAnything() {
    // An hour long track in a music player is a mix or a live set, and still
    // music.
    const core::TrackInfo track = makeTrack(QStringLiteral("First Song"),
                                            QStringLiteral("First Artist"),
                                            {},
                                            60 * 60 * 1000,
                                            QStringLiteral("Spotify"));

    QVERIFY(classifier::scoreTrack(track) < classifier::kMusicScore);
    QCOMPARE(classifier::classifyByRules(track), ContentClass::Music);
}

void TestClassificationRules::aDecisiveSignalOverrulesTheLength_data() {
    QTest::addColumn<core::TrackInfo>("track");

    QTest::newRow("channel artist") << makeTrack(QStringLiteral("First Album"),
                                                 QStringLiteral("First Artist - Topic"),
                                                 {},
                                                 45 * 60 * 1000,
                                                 QStringLiteral("chrome.exe"));
    QTest::newRow("vevo channel") << makeTrack(QStringLiteral("First Album"),
                                               QStringLiteral("First ArtistVEVO"),
                                               {},
                                               45 * 60 * 1000,
                                               QStringLiteral("chrome.exe"));
    QTest::newRow("official marker") << makeTrack(QStringLiteral("First Song (Official Video)"),
                                                  QStringLiteral("Some Channel"),
                                                  {},
                                                  45 * 60 * 1000,
                                                  QStringLiteral("chrome.exe"));
}

void TestClassificationRules::aDecisiveSignalOverrulesTheLength() {
    QFETCH(core::TrackInfo, track);

    // The length argues against music on its own, and loses: a full album
    // upload is three quarters of an hour long and still music.
    QVERIFY(classifier::scoreTrack(track) <= classifier::kNotMusicScore);
    QVERIFY(classifier::hasDecisiveMusicSignal(track));
    QCOMPARE(classifier::classifyByRules(track), ContentClass::Music);
}

void TestClassificationRules::nothingPlayingIsNotMusic() {
    QCOMPARE(classifier::classifyByRules(core::TrackInfo{}), ContentClass::NotMusic);
}

void TestClassificationRules::anUnknownPlayerIsJudgedLikeABrowser() {
    const core::TrackInfo browserTrack = makeTrack(QStringLiteral("First Song"),
                                                   QStringLiteral("Some Channel"),
                                                   {},
                                                   kThreeMinutesMs,
                                                   QStringLiteral("chrome.exe"));
    core::TrackInfo unknownTrack = browserTrack;
    unknownTrack.sourceApp = QStringLiteral("com.example.SomeGame");

    // A player nobody recognises is no more trustworthy than a browser tab.
    QCOMPARE(classifier::classifyByRules(unknownTrack), classifier::classifyByRules(browserTrack));
}

void TestClassificationRules::scoreExplainsTheVerdict() {
    const core::TrackInfo plain = makeTrack(QStringLiteral("First Song"),
                                            QStringLiteral("Some Channel"),
                                            {},
                                            kThreeMinutesMs,
                                            QStringLiteral("chrome.exe"));

    core::TrackInfo withAlbum = plain;
    withAlbum.album = QStringLiteral("Placeholder Album");

    QVERIFY(classifier::scoreTrack(withAlbum) > classifier::scoreTrack(plain));
    QCOMPARE(classifier::scoreTrack(withAlbum) - classifier::scoreTrack(plain),
             classifier::kAlbumScore);
}

QTEST_GUILESS_MAIN(TestClassificationRules)

#include "tst_classification_rules.moc"
