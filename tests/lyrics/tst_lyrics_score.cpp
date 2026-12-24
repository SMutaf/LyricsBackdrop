#include "core/lyrics_document.h"
#include "core/lyrics_result.h"
#include "lyrics/lyrics_score.h"

#include <QObject>
#include <QString>
#include <QTest>

using lw::lyrics::gradeOf;
using lw::lyrics::kTopGrade;
using lw::lyrics::LyricsGrade;

namespace {

// Invented words throughout: a test must never carry real lyrics.
[[nodiscard]] lw::core::LyricsResult syncedResult(bool durationMismatch) {
    lw::core::LyricsResult result;
    result.document = lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First line")}, {2000, QStringLiteral("Second line")}});
    result.providerId = QStringLiteral("placeholder");
    result.durationMismatch = durationMismatch;
    return result;
}

// The same, with the time of a word in it.
[[nodiscard]] lw::core::LyricsResult wordsResult(bool durationMismatch) {
    lw::core::LyricsResult result = syncedResult(durationMismatch);
    result.document = lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First"), {{0, 400, QStringLiteral("First")}}},
         {2000, QStringLiteral("Second line")}});
    return result;
}

[[nodiscard]] lw::core::LyricsResult plainResult() {
    lw::core::LyricsResult result;
    result.document = lw::core::LyricsDocument::plain(QStringLiteral("First line\nSecond line"));
    result.providerId = QStringLiteral("placeholder");
    return result;
}

}  // namespace

class TestLyricsScore : public QObject {
    Q_OBJECT

private slots:
    void gradesWhatASourceFound_data();
    void gradesWhatASourceFound();

    void ranksTimingAboveWords();
    void ranksTimingThatFitsAboveTimingThatDoesNot();
    void theTopGradeIsTimedWordsThatFit();

    void ignoresAMismatchFlagOnWordsWithNoTiming();
};

void TestLyricsScore::gradesWhatASourceFound_data() {
    QTest::addColumn<lw::core::LyricsResult>("result");
    QTest::addColumn<int>("expected");

    QTest::newRow("nothing") << lw::core::LyricsResult::notFound(QStringLiteral("placeholder"))
                             << static_cast<int>(LyricsGrade::None);
    QTest::newRow("plain") << plainResult() << static_cast<int>(LyricsGrade::Plain);
    QTest::newRow("synced, lengths disagree")
        << syncedResult(true) << static_cast<int>(LyricsGrade::SyncedMismatch);
    QTest::newRow("synced, lengths agree")
        << syncedResult(false) << static_cast<int>(LyricsGrade::SyncedMatch);
    QTest::newRow("words timed, lengths disagree")
        << wordsResult(true) << static_cast<int>(LyricsGrade::SyncedMismatch);
    QTest::newRow("words timed, lengths agree")
        << wordsResult(false) << static_cast<int>(LyricsGrade::WordsMatch);
}

void TestLyricsScore::gradesWhatASourceFound() {
    QFETCH(lw::core::LyricsResult, result);
    QFETCH(int, expected);

    QCOMPARE(static_cast<int>(gradeOf(result)), expected);
}

void TestLyricsScore::ranksTimingAboveWords() {
    // Timing is the whole point of the application: words with none of it
    // cannot follow the song.
    QVERIFY(gradeOf(syncedResult(true)) > gradeOf(plainResult()));
}

void TestLyricsScore::ranksTimingThatFitsAboveTimingThatDoesNot() {
    // Timings written for a recording of a different length drift, so they
    // lose to ones written for this recording.
    QVERIFY(gradeOf(syncedResult(false)) > gradeOf(syncedResult(true)));
}

void TestLyricsScore::theTopGradeIsTimedWordsThatFit() {
    // What the aggregator stops waiting on. If anything could outrank this,
    // ending a lookup early would be throwing away a better answer.
    QCOMPARE(gradeOf(wordsResult(false)), kTopGrade);
    QVERIFY(gradeOf(syncedResult(false)) < kTopGrade);
}

void TestLyricsScore::ignoresAMismatchFlagOnWordsWithNoTiming() {
    lw::core::LyricsResult result = plainResult();
    result.durationMismatch = true;

    // Nothing to drift, so the length it was written for changes nothing
    // about how good the answer is.
    QCOMPARE(gradeOf(result), LyricsGrade::Plain);
}

QTEST_GUILESS_MAIN(TestLyricsScore)

#include "tst_lyrics_score.moc"
