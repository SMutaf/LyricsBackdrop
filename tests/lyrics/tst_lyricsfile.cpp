#include "core/lyrics_document.h"
#include "core/lyrics_line.h"
#include "lyrics/lrclib_response.h"
#include "lyrics/lyricsfile.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QTest>

#include <algorithm>

using lw::core::LyricsLine;
using lw::lyrics::linesWithWords;

namespace {

// A song that does not exist, as LRCLIB writes one.
[[nodiscard]] QString placeholderFile() {
    return QStringLiteral("version: '1.0'\n"
                          "metadata:\n"
                          "  title: Placeholder Song\n"
                          "  duration_ms: 30000\n"
                          "lines:\n"
                          "- text: First line of it\n"
                          "  start_ms: 1000\n"
                          "  end_ms: 3000\n"
                          "  words:\n"
                          "  - text: 'First '\n"
                          "    start_ms: 1000\n"
                          "  - text: 'line '\n"
                          "    start_ms: 1600\n"
                          "  - text: 'of '\n"
                          "    start_ms: 2100\n"
                          "  - text: it\n"
                          "    start_ms: 2400\n"
                          "- text: 'It''s the second: line'\n"
                          "  start_ms: 3500\n"
                          "  end_ms: 6000\n"
                          "  words:\n"
                          "  - text: 'It''s '\n"
                          "    start_ms: 3500\n"
                          "  - text: 'the '\n"
                          "    start_ms: 3900\n"
                          "  - text: 'sec'\n"
                          "    start_ms: 4200\n"
                          "  - text: 'ond: '\n"
                          "    start_ms: 4600\n"
                          "  - text: line\n"
                          "    start_ms: 5000\n"
                          "- text: Third\n"
                          "  start_ms: 12000\n"
                          "  end_ms: 13000\n"
                          "  words:\n"
                          "  - text: Third\n"
                          "    start_ms: 12000\n"
                          "plain: |-\n"
                          "  First line of it\n"
                          "  It's the second: line\n"
                          "  Third\n");
}

}  // namespace

// The words' own times, out of the file LRCLIB keeps them in.
class TestLyricsfile : public QObject {
    Q_OBJECT

private slots:
    void readsEachWordWithItsTime();
    void joinsAWordWrittenInPieces();
    void marksAPauseWithAnEmptyLine();
    void readsAFileIndentedAndQuotedAnotherWay();
    void showsALineByItselfWhereItsWordsCannotBeBelieved_data();
    void showsALineByItselfWhereItsWordsCannotBeBelieved();
    void leavesAnUnfinishedFileAlone();
    void survivesAnythingElse_data();
    void survivesAnythingElse();

    void isUsedForTheResultWhereThereIsOne();
    void isLeftAsideWhereThereIsNone();
};

void TestLyricsfile::readsEachWordWithItsTime() {
    const QList<LyricsLine> lines = linesWithWords(placeholderFile());
    QVERIFY(!lines.isEmpty());

    const LyricsLine& first = lines.first();
    QCOMPARE(first.timeMs, 1000);
    QCOMPARE(first.text, QStringLiteral("First line of it"));
    QCOMPARE(first.words.size(), 4);
    QCOMPARE(first.words.at(1).text, QStringLiteral("line"));
    QCOMPARE(first.words.at(1).startMs, 1600);

    // The last word is over when the line is, which the file does say.
    QCOMPARE(first.words.last().endMs, 3000);
}

void TestLyricsfile::joinsAWordWrittenInPieces() {
    const LyricsLine second = linesWithWords(placeholderFile()).at(1);

    // Sung over two notes, and one word all the same.
    QCOMPARE(second.text, QStringLiteral("It's the second: line"));
    QCOMPARE(second.words.size(), 4);
    QCOMPARE(second.words.at(0).text, QStringLiteral("It's"));
    QCOMPARE(second.words.at(2).text, QStringLiteral("second:"));
    QCOMPARE(second.words.at(2).startMs, 4200);
}

void TestLyricsfile::marksAPauseWithAnEmptyLine() {
    const QList<LyricsLine> lines = linesWithWords(placeholderFile());

    // Six seconds between the second line's end and the third, none to speak
    // of between the first and the second, and the end of the song.
    QCOMPARE(lines.size(), 5);
    QVERIFY(lines.at(2).text.isEmpty());
    QCOMPARE(lines.at(2).timeMs, 6000);
    QCOMPARE(lines.at(3).text, QStringLiteral("Third"));
    QVERIFY(lines.at(4).text.isEmpty());
    QCOMPARE(lines.at(4).timeMs, 13000);
}

void TestLyricsfile::readsAFileIndentedAndQuotedAnotherWay() {
    const QList<LyricsLine> lines =
        linesWithWords(QStringLiteral("lines:\r\n"
                                      "  - text: \"A \\\"quoted\\\" caf\\u00e9\"\r\n"
                                      "    start_ms: 100\r\n"
                                      "    words:\r\n"
                                      "      - text: \"A \"\r\n"
                                      "        start_ms: 100\r\n"
                                      "        end_ms: 250\r\n"
                                      "      - text: \"\\\"quoted\\\" \"\r\n"
                                      "        start_ms: 300\r\n"
                                      "      - text: \"caf\\xe9\"\r\n"
                                      "        start_ms: 900\r\n"));

    QCOMPARE(lines.size(), 1);
    QCOMPARE(lines.first().text, QStringLiteral("A \"quoted\" caf\u00e9"));
    QCOMPARE(lines.first().words.size(), 3);
    QCOMPARE(lines.first().words.first().endMs, 250);
}

void TestLyricsfile::showsALineByItselfWhereItsWordsCannotBeBelieved_data() {
    QTest::addColumn<QString>("words");

    QTest::newRow("all at the same moment") << QStringLiteral("  - text: 'One '\n    start_ms: 20000\n"
                                                              "  - text: 'two '\n    start_ms: 20001\n"
                                                              "  - text: three\n    start_ms: 20002\n");
    QTest::newRow("one of them missing") << QStringLiteral("  - text: 'One '\n    start_ms: 20000\n"
                                                           "  - text: three\n    start_ms: 21000\n");
    QTest::newRow("back in time") << QStringLiteral("  - text: 'One '\n    start_ms: 20000\n"
                                                    "  - text: 'two '\n    start_ms: 21000\n"
                                                    "  - text: three\n    start_ms: 20500\n");
    QTest::newRow("after the line is over") << QStringLiteral("  - text: 'One '\n    start_ms: 20000\n"
                                                              "  - text: 'two '\n    start_ms: 21000\n"
                                                              "  - text: three\n    start_ms: 29000\n");
}

void TestLyricsfile::showsALineByItselfWhereItsWordsCannotBeBelieved() {
    QFETCH(QString, words);

    QString file = placeholderFile();
    file.replace(QStringLiteral("plain: |-"),
                 QStringLiteral("- text: One two three\n  start_ms: 20000\n  end_ms: 23000\n  words:\n") +
                     words + QStringLiteral("plain: |-"));

    // Its line is still there, and so are the other lines' words.
    const QList<LyricsLine> lines = linesWithWords(file);
    const auto line = std::find_if(lines.cbegin(), lines.cend(), [](const LyricsLine& one) {
        return one.text == QStringLiteral("One two three");
    });
    QVERIFY(line != lines.cend());
    QCOMPARE(line->timeMs, 20000);
    QVERIFY(line->words.isEmpty());
    QCOMPARE(lines.first().words.size(), 4);
}

void TestLyricsfile::leavesAnUnfinishedFileAlone() {
    // One line of three timed by the word: the LRC with it is the better
    // answer.
    QVERIFY(linesWithWords(QStringLiteral("lines:\n"
                                          "- text: One two\n  start_ms: 0\n  words:\n"
                                          "  - text: 'One '\n    start_ms: 0\n"
                                          "  - text: two\n    start_ms: 500\n"
                                          "- text: Three four\n  start_ms: 1000\n"
                                          "- text: Five six\n  start_ms: 2000\n"))
                .isEmpty());
}

void TestLyricsfile::survivesAnythingElse_data() {
    QTest::addColumn<QString>("file");

    QTest::newRow("nothing") << QString{};
    QTest::newRow("no lines") << QStringLiteral("version: '1.0'\nplain: words\n");
    QTest::newRow("words before any line") << QStringLiteral("lines:\n  words:\n    text: a\n");
    QTest::newRow("not such a file at all") << QStringLiteral("[00:01.00]First line\n- - -\n:::\n  :\n");
    QTest::newRow("cut off") << placeholderFile().left(190);
}

void TestLyricsfile::survivesAnythingElse() {
    QFETCH(QString, file);

    for (const LyricsLine& line : linesWithWords(file)) {
        QVERIFY(line.timeMs >= 0);
    }
}

void TestLyricsfile::isUsedForTheResultWhereThereIsOne() {
    lw::lyrics::LrclibCandidate candidate;
    candidate.durationMs = 30000;
    candidate.syncedLyrics = QStringLiteral("[00:01.00]First line of it");
    candidate.lyricsfile = placeholderFile();
    candidate.hasWordSync = true;

    const lw::core::LyricsDocument document = toLyricsResult(candidate, 30000).document;
    QVERIFY(document.hasWordTimes());
    QCOMPARE(document.lines().size(), 5);

    // And the same song without them: every line, and not one word.
    const lw::core::LyricsDocument plain = document.withoutWordTimes();
    QVERIFY(!plain.hasWordTimes());
    QCOMPARE(plain.lines().size(), 5);
    QCOMPARE(plain.lines().first().text, QStringLiteral("First line of it"));
}

void TestLyricsfile::isLeftAsideWhereThereIsNone() {
    lw::lyrics::LrclibCandidate candidate;
    candidate.durationMs = 30000;
    candidate.syncedLyrics = QStringLiteral("[00:01.00]First line of it");
    candidate.lyricsfile = QStringLiteral("lines:\n- text: Another\n  start_ms: 5\n");
    candidate.hasWordSync = true;

    const lw::core::LyricsDocument document = toLyricsResult(candidate, 30000).document;
    QVERIFY(!document.hasWordTimes());
    QCOMPARE(document.lines().size(), 1);
    QCOMPARE(document.lines().first().timeMs, 1000);
}

QTEST_GUILESS_MAIN(TestLyricsfile)

#include "tst_lyricsfile.moc"
