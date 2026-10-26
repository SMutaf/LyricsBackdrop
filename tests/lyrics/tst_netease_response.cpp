#include "core/enums.h"
#include "core/lyrics_result.h"
#include "lyrics/netease_response.h"

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>
#include <QTest>

using lw::lyrics::chooseNeteaseSong;
using lw::lyrics::NeteaseSong;
using lw::lyrics::parseNeteaseLyrics;
using lw::lyrics::parseNeteaseSongs;
using lw::lyrics::stripCreditLines;
using lw::lyrics::toNeteaseResult;

namespace {

// Invented throughout: a test must never carry real song data or lyrics.
const QByteArray kSearchAnswer = QByteArrayLiteral(
    R"({"result":{"songCount":2,"songs":[)"
    R"({"id":11,"name":"First Song","duration":180000,)"
    R"("artists":[{"id":1,"name":"First Artist"}],"album":{"id":2,"name":"First Album"}},)"
    R"({"id":22,"name":"Second Song","duration":240000,)"
    R"("artists":[{"id":3,"name":"Second Artist"}],"album":{"id":4,"name":"Second Album"}})"
    R"(]},"code":200})");

const QByteArray kLyricAnswer = QByteArrayLiteral(
    R"({"sgc":false,"lrc":{"version":3,"lyric":"[00:01.00]First line\n[00:05.00]Second line"}})");

[[nodiscard]] NeteaseSong song(qint64 id, const QString& title, qint64 durationMs) {
    NeteaseSong value;
    value.id = id;
    value.title = title;
    value.artist = QStringLiteral("First Artist");
    value.durationMs = durationMs;
    return value;
}

}  // namespace

class TestNeteaseResponse : public QObject {
    Q_OBJECT

private slots:
    void readsTheSearchAnswer();
    void readsBothShapesOfTheSearchAnswer();
    void survivesRubbish_data();
    void survivesRubbish();
    void leavesOutSongsItCannotIdentify();

    void readsTheLyricsAnswer();
    void readsNothingWhenTheSongHasNoLyrics_data();
    void readsNothingWhenTheSongHasNoLyrics();

    void dropsTheCreditLinesAtTheTop();
    void keepsWordsThatMerelyContainAColon();
    void leavesOrdinaryLyricsAlone();

    void picksTheSongWhoseNameMatches();
    void picksTheClosestLengthAmongNamesThatMatch();
    void acceptsALengthMatchWhenTheNameDoesNot();
    void refusesASongThatAgreesOnNeither();
    void refusesAnEmptyList();

    void buildsASyncedResult();
    void flagsAVersionWrittenForADifferentLength();
    void findsNothingInAnEmptyFile();
};

void TestNeteaseResponse::readsTheSearchAnswer() {
    const QList<NeteaseSong> songs = parseNeteaseSongs(kSearchAnswer);

    QCOMPARE(songs.size(), 2);
    QCOMPARE(songs.at(0).id, 11);
    QCOMPARE(songs.at(0).title, QStringLiteral("First Song"));
    QCOMPARE(songs.at(0).artist, QStringLiteral("First Artist"));
    QCOMPARE(songs.at(0).album, QStringLiteral("First Album"));
    QCOMPARE(songs.at(0).durationMs, 180000);
}

void TestNeteaseResponse::readsBothShapesOfTheSearchAnswer() {
    // The service answers with "artists" and "duration" in one place and
    // "ar" and "dt" in another, for the same thing.
    const QByteArray newer =
        QByteArrayLiteral(R"({"result":{"songs":[{"id":33,"name":"First Song","dt":180000,)"
                          R"("ar":[{"name":"First Artist"}],"album":{"name":"First Album"}}]}})");

    const QList<NeteaseSong> songs = parseNeteaseSongs(newer);

    QCOMPARE(songs.size(), 1);
    QCOMPARE(songs.at(0).artist, QStringLiteral("First Artist"));
    QCOMPARE(songs.at(0).durationMs, 180000);
}

void TestNeteaseResponse::survivesRubbish_data() {
    QTest::addColumn<QByteArray>("json");

    QTest::newRow("empty") << QByteArray{};
    QTest::newRow("not json") << QByteArrayLiteral("<html>no</html>");
    QTest::newRow("an array") << QByteArrayLiteral("[1,2,3]");
    QTest::newRow("no result") << QByteArrayLiteral(R"({"code":500})");
    QTest::newRow("no songs") << QByteArrayLiteral(R"({"result":{"songCount":0}})");
}

void TestNeteaseResponse::survivesRubbish() {
    QFETCH(QByteArray, json);

    // A source that cannot read an answer has found nothing, which is not
    // the same as the service being down and must not look like it.
    QVERIFY(parseNeteaseSongs(json).isEmpty());
    QVERIFY(parseNeteaseLyrics(json).isEmpty());
}

void TestNeteaseResponse::leavesOutSongsItCannotIdentify() {
    const QByteArray mixed =
        QByteArrayLiteral(R"({"result":{"songs":[{"id":0,"name":"No Identifier"},)"
                          R"({"id":44,"name":""},)"
                          R"({"id":55,"name":"First Song","duration":180000}]}})");

    const QList<NeteaseSong> songs = parseNeteaseSongs(mixed);

    // Without an identifier there is nothing to ask for, and without a name
    // there is nothing to match against.
    QCOMPARE(songs.size(), 1);
    QCOMPARE(songs.at(0).id, 55);
}

void TestNeteaseResponse::readsTheLyricsAnswer() {
    QCOMPARE(parseNeteaseLyrics(kLyricAnswer),
             QStringLiteral("[00:01.00]First line\n[00:05.00]Second line"));
}

void TestNeteaseResponse::readsNothingWhenTheSongHasNoLyrics_data() {
    QTest::addColumn<QByteArray>("json");

    QTest::newRow("said plainly") << QByteArrayLiteral(R"({"nolyric":true})");
    QTest::newRow("not collected") << QByteArrayLiteral(R"({"uncollected":true})");
    QTest::newRow("empty lrc") << QByteArrayLiteral(R"({"lrc":{"lyric":""}})");
    QTest::newRow("no lrc at all") << QByteArrayLiteral(R"({"sgc":false})");
}

void TestNeteaseResponse::readsNothingWhenTheSongHasNoLyrics() {
    QFETCH(QByteArray, json);

    QVERIFY(parseNeteaseLyrics(json).isEmpty());
}

void TestNeteaseResponse::dropsTheCreditLinesAtTheTop() {
    const QString withCredits = QStringLiteral("[00:00.000] 作词 : First Writer\n"
                                               "[00:01.000] 作曲 : Second Writer\n"
                                               "[00:02.000]Producer : Third Person\n"
                                               "[00:10.000]First line\n"
                                               "[00:14.000]Second line");

    const QString cleaned = stripCreditLines(withCredits);

    // These carry timestamps, so without this the first thing shown for a
    // song is the name of whoever wrote it.
    QVERIFY2(!cleaned.contains(QStringLiteral("First Writer")), qPrintable(cleaned));
    QVERIFY2(!cleaned.contains(QStringLiteral("Third Person")), qPrintable(cleaned));
    QVERIFY(cleaned.contains(QStringLiteral("First line")));
    QVERIFY(cleaned.contains(QStringLiteral("Second line")));
}

void TestNeteaseResponse::keepsWordsThatMerelyContainAColon() {
    const QString lyrics = QStringLiteral("[00:10.000]She said : first line\n"
                                          "[00:14.000]Second line");

    // The rule is the credit words, not the punctuation. Stripping every
    // line with a colon in it would eat real lyrics.
    QCOMPARE(stripCreditLines(lyrics), lyrics);
}

void TestNeteaseResponse::leavesOrdinaryLyricsAlone() {
    const QString lyrics =
        QStringLiteral("[00:01.00]First line\n[00:05.00]Second line\n[00:09.00]Third line");

    QCOMPARE(stripCreditLines(lyrics), lyrics);
}

void TestNeteaseResponse::picksTheSongWhoseNameMatches() {
    const QList<NeteaseSong> songs = {
        song(1, QStringLiteral("Something Else"), 180000),
        song(2, QStringLiteral("First Song"), 300000),
    };

    // The name is the stronger signal: a song with the right length and the
    // wrong name is a different song.
    QCOMPARE(chooseNeteaseSong(songs, QStringLiteral("First Song"), 180000), 1);
}

void TestNeteaseResponse::picksTheClosestLengthAmongNamesThatMatch() {
    const QList<NeteaseSong> songs = {
        song(1, QStringLiteral("First Song"), 240000),
        song(2, QStringLiteral("First Song"), 181000),
        song(3, QStringLiteral("First Song"), 200000),
    };

    // Several recordings of the same song; the one that lasts as long as
    // what is playing is the one whose timings will fit.
    QCOMPARE(chooseNeteaseSong(songs, QStringLiteral("First Song"), 180000), 1);
}

void TestNeteaseResponse::acceptsALengthMatchWhenTheNameDoesNot() {
    const QList<NeteaseSong> songs = {
        song(1, QStringLiteral("First Song (Remastered 2011)"), 180500),
    };

    // Databases spell the same recording differently. A length that agrees
    // to within the tolerance is enough to go on.
    QCOMPARE(chooseNeteaseSong(songs, QStringLiteral("First Song"), 180000), 0);
}

void TestNeteaseResponse::refusesASongThatAgreesOnNeither() {
    const QList<NeteaseSong> songs = {
        song(1, QStringLiteral("Something Else Entirely"), 300000),
    };

    // The search answers with whatever shares a word. Showing the wrong
    // words confidently is worse than showing none.
    QCOMPARE(chooseNeteaseSong(songs, QStringLiteral("First Song"), 180000), -1);
}

void TestNeteaseResponse::refusesAnEmptyList() {
    QCOMPARE(chooseNeteaseSong({}, QStringLiteral("First Song"), 180000), -1);
}

void TestNeteaseResponse::buildsASyncedResult() {
    const lw::core::LyricsResult result =
        toNeteaseResult(song(1, QStringLiteral("First Song"), 180000),
                        QStringLiteral("[00:01.00]First line\n[00:05.00]Second line"),
                        180000);

    QVERIFY(result.found());
    QCOMPARE(result.kind(), lw::core::LyricsKind::Synced);
    QCOMPARE(result.document.lines().size(), 2);
    QCOMPARE(result.providerId, QStringLiteral("netease"));
    QVERIFY(!result.durationMismatch);
}

void TestNeteaseResponse::flagsAVersionWrittenForADifferentLength() {
    const lw::core::LyricsResult result =
        toNeteaseResult(song(1, QStringLiteral("First Song"), 300000),
                        QStringLiteral("[00:01.00]First line\n[00:05.00]Second line"),
                        180000);

    // Still usable, and the flag is what lets the aggregator rank it below a
    // version that fits.
    QVERIFY(result.found());
    QVERIFY(result.durationMismatch);
}

void TestNeteaseResponse::findsNothingInAnEmptyFile() {
    const lw::core::LyricsResult result =
        toNeteaseResult(song(1, QStringLiteral("First Song"), 180000), QString{}, 180000);

    QVERIFY(!result.found());
}

QTEST_GUILESS_MAIN(TestNeteaseResponse)

#include "tst_netease_response.moc"
