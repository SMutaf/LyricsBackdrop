#include "core/enums.h"
#include "core/lyrics_result.h"
#include "lyrics/lrclib_response.h"

#include <QByteArray>
#include <QObject>
#include <QTest>

using namespace lw;
using lyrics::LrclibCandidate;

namespace {

QByteArray candidateJson(const QString& synced, const QString& plain, double durationSeconds) {
    return QStringLiteral(R"({"id":1,"trackName":"First Song","artistName":"First Artist",)"
                          R"("albumName":"Placeholder Album","duration":%1,"instrumental":false,)"
                          R"("plainLyrics":"%2","syncedLyrics":"%3"})")
        .arg(durationSeconds)
        .arg(plain, synced)
        .toUtf8();
}

LrclibCandidate makeCandidate(qint64 durationMs, bool synced, bool instrumental = false) {
    LrclibCandidate candidate;
    candidate.trackName = QStringLiteral("First Song");
    candidate.artistName = QStringLiteral("First Artist");
    candidate.durationMs = durationMs;
    candidate.instrumental = instrumental;
    if (!instrumental) {
        candidate.plainLyrics = QStringLiteral("First line\nSecond line");
        if (synced) {
            candidate.syncedLyrics = QStringLiteral("[00:01.00]First line\n[00:05.00]Second line");
        }
    }
    return candidate;
}

}  // namespace

class TestLrclibResponse : public QObject {
    Q_OBJECT

private slots:
    void readsASingleCandidate();
    void readsAnArrayOfCandidates();
    void readsASingleObjectFromTheArrayReader();
    void survivesUnreadableJson_data();
    void survivesUnreadableJson();

    void choosesNothingFromAnEmptyList();
    void skipsInstrumentalsAndEmptyCandidates();
    void prefersAMatchingDuration();
    void prefersSyncedWhenDurationsAreEqual();
    void prefersTimedWordsAmongSyncedThatFit();
    void takesTheClosestWhenNothingMatches();
    void ignoresDurationWhenTheTrackLengthIsUnknown();

    void buildsASyncedResult();
    void fallsBackToPlainLyrics();
    void flagsADurationMismatch();
    void doesNotFlagAMatchWithinTolerance();
    void doesNotFlagWhenTheDurationIsUnknown();
    void returnsNothingForAnInstrumental();
};

void TestLrclibResponse::readsASingleCandidate() {
    const LrclibCandidate candidate = lyrics::parseLrclibCandidate(
        candidateJson(QStringLiteral("[00:01.00]First line"), QStringLiteral("First line"), 185.5));

    QCOMPARE(candidate.trackName, QStringLiteral("First Song"));
    QCOMPARE(candidate.artistName, QStringLiteral("First Artist"));
    QCOMPARE(candidate.albumName, QStringLiteral("Placeholder Album"));
    QCOMPARE(candidate.durationMs, 185500);
    QVERIFY(!candidate.instrumental);
    QVERIFY(candidate.hasLyrics());
}

void TestLrclibResponse::readsAnArrayOfCandidates() {
    const QByteArray json =
        QByteArrayLiteral("[") + candidateJson(QString{}, QStringLiteral("First line"), 180) +
        QByteArrayLiteral(",") + candidateJson(QString{}, QStringLiteral("Second line"), 200) +
        QByteArrayLiteral("]");

    const QList<LrclibCandidate> candidates = lyrics::parseLrclibCandidates(json);
    QCOMPARE(candidates.size(), 2);
    QCOMPARE(candidates.at(0).durationMs, 180000);
    QCOMPARE(candidates.at(1).durationMs, 200000);
}

void TestLrclibResponse::readsASingleObjectFromTheArrayReader() {
    const QList<LrclibCandidate> candidates =
        lyrics::parseLrclibCandidates(candidateJson(QString{}, QStringLiteral("First line"), 180));

    QCOMPARE(candidates.size(), 1);
}

void TestLrclibResponse::survivesUnreadableJson_data() {
    QTest::addColumn<QByteArray>("json");

    QTest::newRow("empty") << QByteArray{};
    QTest::newRow("truncated") << QByteArrayLiteral(R"({"trackName": "First)");
    QTest::newRow("not json") << QByteArrayLiteral("<html>503</html>");
    QTest::newRow("wrong types") << QByteArrayLiteral(R"({"duration": "long", "id": {}})");
    QTest::newRow("null") << QByteArrayLiteral("null");
}

void TestLrclibResponse::survivesUnreadableJson() {
    QFETCH(QByteArray, json);

    // A body that cannot be read means this source found nothing; it is never
    // an error and never a crash.
    const LrclibCandidate candidate = lyrics::parseLrclibCandidate(json);
    QVERIFY(!candidate.hasLyrics());
    QVERIFY(lyrics::parseLrclibCandidates(json).isEmpty() ||
            !lyrics::parseLrclibCandidates(json).constFirst().hasLyrics());
}

void TestLrclibResponse::choosesNothingFromAnEmptyList() {
    QCOMPARE(lyrics::chooseLrclibCandidate({}, 180000), -1);
}

void TestLrclibResponse::skipsInstrumentalsAndEmptyCandidates() {
    const QList<LrclibCandidate> candidates{
        makeCandidate(180000, false, true),
        LrclibCandidate{},
        makeCandidate(180000, true),
    };

    QCOMPARE(lyrics::chooseLrclibCandidate(candidates, 180000), 2);
}

void TestLrclibResponse::prefersAMatchingDuration() {
    const QList<LrclibCandidate> candidates{
        makeCandidate(240000, true),
        makeCandidate(180000, false),
    };

    // A version that fits the track beats one that merely has synced lyrics:
    // lyrics for a different recording scroll wrong from the first line.
    QCOMPARE(lyrics::chooseLrclibCandidate(candidates, 180500), 1);
}

void TestLrclibResponse::prefersSyncedWhenDurationsAreEqual() {
    const QList<LrclibCandidate> candidates{
        makeCandidate(180000, false),
        makeCandidate(180000, true),
    };

    QCOMPARE(lyrics::chooseLrclibCandidate(candidates, 180000), 1);
}

void TestLrclibResponse::prefersTimedWordsAmongSyncedThatFit() {
    LrclibCandidate byTheWord = makeCandidate(181000, true);
    byTheWord.hasWordSync = true;
    LrclibCandidate another = makeCandidate(240000, true);
    another.hasWordSync = true;

    // A second off is the same recording, and the words' times are worth
    // more than that second; a minute off is another recording.
    QCOMPARE(lyrics::chooseLrclibCandidate({makeCandidate(180000, true), byTheWord}, 180000), 1);
    QCOMPARE(lyrics::chooseLrclibCandidate({makeCandidate(180000, true), another}, 180000), 0);
}

void TestLrclibResponse::takesTheClosestWhenNothingMatches() {
    const QList<LrclibCandidate> candidates{
        makeCandidate(240000, true),
        makeCandidate(190000, true),
        makeCandidate(300000, true),
    };

    QCOMPARE(lyrics::chooseLrclibCandidate(candidates, 180000), 1);
}

void TestLrclibResponse::ignoresDurationWhenTheTrackLengthIsUnknown() {
    const QList<LrclibCandidate> candidates{
        makeCandidate(240000, false),
        makeCandidate(190000, true),
    };

    // Nothing can be judged by duration, so the synced version wins.
    QCOMPARE(lyrics::chooseLrclibCandidate(candidates, 0), 1);
}

void TestLrclibResponse::buildsASyncedResult() {
    const core::LyricsResult result = lyrics::toLyricsResult(makeCandidate(180000, true), 180000);

    QVERIFY(result.found());
    QCOMPARE(result.kind(), core::LyricsKind::Synced);
    QCOMPARE(result.document.lines().size(), 2);
    QCOMPARE(result.document.lines().at(0).timeMs, 1000);
    QCOMPARE(result.providerId, QStringLiteral("lrclib"));
    QVERIFY(!result.durationMismatch);
}

void TestLrclibResponse::fallsBackToPlainLyrics() {
    const core::LyricsResult result = lyrics::toLyricsResult(makeCandidate(180000, false), 180000);

    QVERIFY(result.found());
    QCOMPARE(result.kind(), core::LyricsKind::Plain);
    QCOMPARE(result.document.plainText(), QStringLiteral("First line\nSecond line"));
}

void TestLrclibResponse::flagsADurationMismatch() {
    const core::LyricsResult result = lyrics::toLyricsResult(makeCandidate(240000, true), 180000);

    QVERIFY(result.found());
    QVERIFY(result.durationMismatch);
}

void TestLrclibResponse::doesNotFlagAMatchWithinTolerance() {
    const core::LyricsResult result = lyrics::toLyricsResult(makeCandidate(181500, true), 180000);

    QVERIFY(result.found());
    QVERIFY(!result.durationMismatch);
}

void TestLrclibResponse::doesNotFlagWhenTheDurationIsUnknown() {
    QVERIFY(!lyrics::toLyricsResult(makeCandidate(240000, true), 0).durationMismatch);
    QVERIFY(!lyrics::toLyricsResult(makeCandidate(0, true), 180000).durationMismatch);
}

void TestLrclibResponse::returnsNothingForAnInstrumental() {
    const core::LyricsResult result =
        lyrics::toLyricsResult(makeCandidate(180000, true, true), 180000);

    QVERIFY(!result.found());
}

QTEST_GUILESS_MAIN(TestLrclibResponse)

#include "tst_lrclib_response.moc"
