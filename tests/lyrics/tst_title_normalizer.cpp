#include "core/track_info.h"
#include "lyrics/title_normalizer.h"

#include <QObject>
#include <QString>
#include <QTest>

using namespace lw;
using lyrics::NormalizedTrack;

// Every name here is invented. The point of the suite is the shape of the
// text, never a particular song.
class TestTitleNormalizer : public QObject {
    Q_OBJECT

private slots:
    void normalizesTitles_data();
    void normalizesTitles();

    void normalizesArtists_data();
    void normalizesArtists();

    void recognisesChannelNames_data();
    void recognisesChannelNames();

    void splitsArtistAndTitle_data();
    void splitsArtistAndTitle();

    void leavesAnAmbiguousDashAlone();
    void carriesDurationAndAlbumThrough();
    void handlesEmptyInput();
    void neverReturnsAnEmptyTitleForNonEmptyInput_data();
    void neverReturnsAnEmptyTitleForNonEmptyInput();
};

void TestTitleNormalizer::normalizesTitles_data() {
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("expected");

    const QString song = QStringLiteral("First Song");

    QTest::newRow("plain") << song << song;
    QTest::newRow("whitespace") << QStringLiteral("  First   Song  ") << song;

    QTest::newRow("official video") << QStringLiteral("First Song (Official Video)") << song;
    QTest::newRow("official music video")
        << QStringLiteral("First Song (Official Music Video)") << song;
    QTest::newRow("official audio") << QStringLiteral("First Song (Official Audio)") << song;
    QTest::newRow("lyric video brackets") << QStringLiteral("First Song [Lyric Video]") << song;
    QTest::newRow("lyrics") << QStringLiteral("First Song (Lyrics)") << song;
    QTest::newRow("visualizer") << QStringLiteral("First Song (Visualizer)") << song;
    QTest::newRow("mv") << QStringLiteral("First Song (M/V)") << song;
    QTest::newRow("quality tag") << QStringLiteral("First Song [HD]") << song;
    QTest::newRow("case insensitive") << QStringLiteral("First Song (OFFICIAL VIDEO)") << song;
    QTest::newRow("two junk groups") << QStringLiteral("First Song (Official Video) [HD]") << song;

    QTest::newRow("remastered with year") << QStringLiteral("First Song - Remastered 2011") << song;
    QTest::newRow("remaster leading year") << QStringLiteral("First Song - 2011 Remaster") << song;
    QTest::newRow("remastered bare") << QStringLiteral("First Song - Remastered") << song;
    QTest::newRow("en dash remaster") << QStringLiteral("First Song – Remastered") << song;

    QTest::newRow("remastered bracketed") << QStringLiteral("First Song (Remastered)") << song;
    QTest::newRow("remaster and quality") << QStringLiteral("First Song [HD Remaster]") << song;
    QTest::newRow("remastered version")
        << QStringLiteral("First Song (2011 Remastered Version)") << song;
    QTest::newRow("quality in the middle")
        << QStringLiteral("First Song (Official 4K Video)") << song;
    QTest::newRow("video after a dash") << QStringLiteral("First Song - Official Video") << song;

    QTest::newRow("feat bracketed") << QStringLiteral("First Song (feat. Second Artist)") << song;
    QTest::newRow("ft bracketed") << QStringLiteral("First Song [ft. Second Artist]") << song;
    QTest::newRow("featuring trailing")
        << QStringLiteral("First Song featuring Second Artist") << song;
    QTest::newRow("feat trailing after dash")
        << QStringLiteral("First Song - feat. Second Artist") << song;
    QTest::newRow("feat and video")
        << QStringLiteral("First Song (feat. Second Artist) (Official Video)") << song;

    // Brackets that are part of the name stay.
    QTest::newRow("meaningful brackets kept")
        << QStringLiteral("First Song (Reprise)") << QStringLiteral("First Song (Reprise)");
    QTest::newRow("full version kept") << QStringLiteral("First Song (Full Version)")
                                       << QStringLiteral("First Song (Full Version)");
    QTest::newRow("year kept") << QStringLiteral("First Song (2011)")
                               << QStringLiteral("First Song (2011)");
    QTest::newRow("a song called Video kept")
        << QStringLiteral("First Artist - Video") << QStringLiteral("First Artist - Video");
    QTest::newRow("live kept") << QStringLiteral("First Song (Live)")
                               << QStringLiteral("First Song (Live)");
    QTest::newRow("remix kept") << QStringLiteral("First Song (Second Artist Remix)")
                                << QStringLiteral("First Song (Second Artist Remix)");
}

void TestTitleNormalizer::normalizesTitles() {
    QFETCH(QString, input);
    QFETCH(QString, expected);

    QCOMPARE(lyrics::normalizeTitle(input), expected);
}

void TestTitleNormalizer::normalizesArtists_data() {
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("expected");

    const QString artist = QStringLiteral("First Artist");

    QTest::newRow("plain") << artist << artist;
    QTest::newRow("whitespace") << QStringLiteral("  First  Artist ") << artist;
    QTest::newRow("vevo") << QStringLiteral("First ArtistVEVO") << artist;
    QTest::newRow("vevo lowercase") << QStringLiteral("First Artistvevo") << artist;
    QTest::newRow("topic") << QStringLiteral("First Artist - Topic") << artist;
    QTest::newRow("topic en dash") << QStringLiteral("First Artist – Topic") << artist;
    QTest::newRow("official channel")
        << QStringLiteral("First Artist - Official Channel") << artist;
    QTest::newRow("official artist channel")
        << QStringLiteral("First Artist - Official Artist Channel") << artist;

    // A name that merely contains the letters is not a channel.
    QTest::newRow("vevo alone") << QStringLiteral("VEVO") << QStringLiteral("VEVO");
    QTest::newRow("topic inside") << QStringLiteral("Topic Of Conversation")
                                  << QStringLiteral("Topic Of Conversation");
}

void TestTitleNormalizer::normalizesArtists() {
    QFETCH(QString, input);
    QFETCH(QString, expected);

    QCOMPARE(lyrics::normalizeArtist(input), expected);
}

void TestTitleNormalizer::recognisesChannelNames_data() {
    QTest::addColumn<QString>("input");
    QTest::addColumn<bool>("expected");

    QTest::newRow("vevo") << QStringLiteral("First ArtistVEVO") << true;
    QTest::newRow("topic") << QStringLiteral("First Artist - Topic") << true;
    QTest::newRow("plain artist") << QStringLiteral("First Artist") << false;
    QTest::newRow("empty") << QString{} << false;
    QTest::newRow("vevo alone") << QStringLiteral("VEVO") << false;
}

void TestTitleNormalizer::recognisesChannelNames() {
    QFETCH(QString, input);
    QFETCH(bool, expected);

    QCOMPARE(lyrics::looksLikeChannelName(input), expected);
}

void TestTitleNormalizer::splitsArtistAndTitle_data() {
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("artist");
    QTest::addColumn<QString>("expectedTitle");
    QTest::addColumn<QString>("expectedArtist");

    const QString song = QStringLiteral("First Song");
    const QString artist = QStringLiteral("First Artist");

    QTest::newRow("no artist field")
        << QStringLiteral("First Artist - First Song") << QString{} << song << artist;
    QTest::newRow("no artist field with video")
        << QStringLiteral("First Artist - First Song (Official Video)") << QString{} << song
        << artist;
    QTest::newRow("en dash") << QStringLiteral("First Artist – First Song") << QString{} << song
                             << artist;
    QTest::newRow("artist repeated in title")
        << QStringLiteral("First Artist - First Song") << artist << song << artist;
    QTest::newRow("artist repeated, channel name")
        << QStringLiteral("First Artist - First Song") << QStringLiteral("First ArtistVEVO") << song
        << artist;
    QTest::newRow("artist repeated in other case")
        << QStringLiteral("FIRST ARTIST - First Song") << artist << song << artist;
    QTest::newRow("topic channel") << QStringLiteral("First Artist - First Song")
                                   << QStringLiteral("First Artist - Topic") << song << artist;

    // What a browser actually reports: the video's title in one field and
    // the channel's handle in the other, spelled however it was registered.
    QTest::newRow("channel without the space") << QStringLiteral("First Artist - First Song")
                                               << QStringLiteral("FirstArtist") << song << artist;
    QTest::newRow("channel with a dot") << QStringLiteral("First Artist - First Song")
                                        << QStringLiteral("first.artist") << song << artist;
    QTest::newRow("channel with an underscore") << QStringLiteral("First Artist - First Song")
                                                << QStringLiteral("First_Artist") << song << artist;
    QTest::newRow("run-together channel on a vevo account")
        << QStringLiteral("First Artist - First Song") << QStringLiteral("FirstArtistVEVO") << song
        << artist;

    QTest::newRow("official in front of the name")
        << QStringLiteral("First Artist - First Song") << QStringLiteral("Official First Artist")
        << song << artist;
    QTest::newRow("a run-together official channel")
        << QStringLiteral("First Artist - First Song") << QStringLiteral("FirstArtistOfficial")
        << song << artist;
    QTest::newRow("an artist who is really called official")
        << song << QStringLiteral("Official First Artist") << song
        << QStringLiteral("Official First Artist");

    // Somebody else's name in the title is somebody else. Guessing here
    // would search for a song that does not exist.
    QTest::newRow("a different name in the title")
        << QStringLiteral("Second Artist - First Song") << QStringLiteral("FirstArtist")
        << QStringLiteral("Second Artist - First Song") << QStringLiteral("FirstArtist");

    QTest::newRow("already separate") << song << artist << song << artist;
}

void TestTitleNormalizer::splitsArtistAndTitle() {
    QFETCH(QString, title);
    QFETCH(QString, artist);
    QFETCH(QString, expectedTitle);
    QFETCH(QString, expectedArtist);

    core::TrackInfo track;
    track.title = title;
    track.artist = artist;

    const NormalizedTrack normalized = lyrics::normalize(track);
    QCOMPARE(normalized.title, expectedTitle);
    QCOMPARE(normalized.artist, expectedArtist);
}

void TestTitleNormalizer::leavesAnAmbiguousDashAlone() {
    core::TrackInfo track;
    track.title = QStringLiteral("Second Song - Third Song");
    track.artist = QStringLiteral("First Artist");

    // The part before the dash is not the artist, so this could be a song
    // whose name contains a dash. Guessing would search for something that
    // does not exist.
    const NormalizedTrack normalized = lyrics::normalize(track);
    QCOMPARE(normalized.title, QStringLiteral("Second Song - Third Song"));
    QCOMPARE(normalized.artist, QStringLiteral("First Artist"));
}

void TestTitleNormalizer::carriesDurationAndAlbumThrough() {
    core::TrackInfo track;
    track.title = QStringLiteral("First Song (Official Video)");
    track.artist = QStringLiteral("First ArtistVEVO");
    track.album = QStringLiteral("  Placeholder   Album ");
    track.durationMs = 185000;

    const NormalizedTrack normalized = lyrics::normalize(track);
    QCOMPARE(normalized.title, QStringLiteral("First Song"));
    QCOMPARE(normalized.artist, QStringLiteral("First Artist"));
    QCOMPARE(normalized.album, QStringLiteral("Placeholder Album"));
    QCOMPARE(normalized.durationMs, 185000);
}

void TestTitleNormalizer::handlesEmptyInput() {
    QCOMPARE(lyrics::normalizeTitle(QString{}), QString{});
    QCOMPARE(lyrics::normalizeArtist(QString{}), QString{});

    const NormalizedTrack normalized = lyrics::normalize(core::TrackInfo{});
    QVERIFY(normalized.isEmpty());
}

void TestTitleNormalizer::neverReturnsAnEmptyTitleForNonEmptyInput_data() {
    QTest::addColumn<QString>("input");

    // Titles that are decoration from end to end. Searching for the original
    // is useless, but returning nothing would be worse: it would look like a
    // track with no name at all.
    QTest::newRow("only junk") << QStringLiteral("(Official Video)");
    QTest::newRow("only feature") << QStringLiteral("feat. Second Artist");
    QTest::newRow("only a dash") << QStringLiteral("-");
    QTest::newRow("only brackets") << QStringLiteral("[]");
}

void TestTitleNormalizer::neverReturnsAnEmptyTitleForNonEmptyInput() {
    QFETCH(QString, input);

    QVERIFY(!lyrics::normalizeTitle(input).isEmpty());
}

QTEST_GUILESS_MAIN(TestTitleNormalizer)

#include "tst_title_normalizer.moc"
