#include "core/enums.h"
#include "core/lrc_parser.h"
#include "core/lyrics_document.h"

#include <QObject>
#include <QString>
#include <QTest>

using namespace lw::core;

class TestLrcParser : public QObject {
    Q_OBJECT

private slots:
    void parsesASimpleFile();
    void parsesTimestampPrecisions_data();
    void parsesTimestampPrecisions();
    void acceptsMinutesBeyondAnHour();
    void repeatsTextForEveryTimestampOnALine();
    void sortsLinesThatArriveOutOfOrder();
    void keepsEmptyLinesThatCarryATimestamp();
    void readsMetadataTags();
    void reportsTheOffsetTagWithoutApplyingIt();
    void readsTheLengthTag();
    void acceptsEveryLineEnding();
    void fallsBackToPlainLyricsWithoutTimestamps();
    void dropsMetadataFromPlainLyrics();
    void rejectsMalformedTimestamps_data();
    void rejectsMalformedTimestamps();
    void survivesGarbage_data();
    void survivesGarbage();
    void keepsBracketsInsideTheText();
    void returnsAnEmptyDocumentForEmptyInput();
};

void TestLrcParser::parsesASimpleFile() {
    const LrcParseResult result = parseLrc(QStringLiteral("[00:01.00]First line\n"
                                                          "[00:12.50]Second line\n"
                                                          "[01:00.00]Third line\n"));

    QCOMPARE(result.document.kind(), LyricsKind::Synced);
    QCOMPARE(result.document.lines().size(), 3);
    QCOMPARE(result.document.lines().at(0).timeMs, 1000);
    QCOMPARE(result.document.lines().at(0).text, QStringLiteral("First line"));
    QCOMPARE(result.document.lines().at(1).timeMs, 12500);
    QCOMPARE(result.document.lines().at(2).timeMs, 60000);
    QCOMPARE(result.document.lines().at(2).text, QStringLiteral("Third line"));
}

void TestLrcParser::parsesTimestampPrecisions_data() {
    QTest::addColumn<QString>("tag");
    QTest::addColumn<qint64>("expectedMs");

    QTest::newRow("no fraction") << QStringLiteral("[00:09]") << qint64{9000};
    QTest::newRow("tenths") << QStringLiteral("[00:09.4]") << qint64{9400};
    QTest::newRow("hundredths") << QStringLiteral("[00:09.45]") << qint64{9450};
    QTest::newRow("milliseconds") << QStringLiteral("[00:09.456]") << qint64{9456};
    QTest::newRow("extra digits dropped") << QStringLiteral("[00:09.4567]") << qint64{9456};
    QTest::newRow("colon as separator") << QStringLiteral("[00:09:45]") << qint64{9450};
    QTest::newRow("single digit minute") << QStringLiteral("[1:09.00]") << qint64{69000};
}

void TestLrcParser::parsesTimestampPrecisions() {
    QFETCH(QString, tag);
    QFETCH(qint64, expectedMs);

    const LrcParseResult result = parseLrc(tag + QStringLiteral("First line"));

    QCOMPARE(result.document.kind(), LyricsKind::Synced);
    QCOMPARE(result.document.lines().size(), 1);
    QCOMPARE(result.document.lines().at(0).timeMs, expectedMs);
}

void TestLrcParser::acceptsMinutesBeyondAnHour() {
    const LrcParseResult result = parseLrc(QStringLiteral("[62:30.00]First line"));

    QCOMPARE(result.document.lines().size(), 1);
    QCOMPARE(result.document.lines().at(0).timeMs, 3750000);
}

void TestLrcParser::repeatsTextForEveryTimestampOnALine() {
    const LrcParseResult result =
        parseLrc(QStringLiteral("[00:10.00][00:30.00][01:10.00]Repeated line"));

    QCOMPARE(result.document.lines().size(), 3);
    QCOMPARE(result.document.lines().at(0).timeMs, 10000);
    QCOMPARE(result.document.lines().at(1).timeMs, 30000);
    QCOMPARE(result.document.lines().at(2).timeMs, 70000);
    for (const LyricsLine& line : result.document.lines()) {
        QCOMPARE(line.text, QStringLiteral("Repeated line"));
    }
}

void TestLrcParser::sortsLinesThatArriveOutOfOrder() {
    const LrcParseResult result = parseLrc(QStringLiteral("[00:30.00]Third line\n"
                                                          "[00:10.00]First line\n"
                                                          "[00:20.00]Second line\n"));

    QCOMPARE(result.document.lines().size(), 3);
    QCOMPARE(result.document.lines().at(0).text, QStringLiteral("First line"));
    QCOMPARE(result.document.lines().at(1).text, QStringLiteral("Second line"));
    QCOMPARE(result.document.lines().at(2).text, QStringLiteral("Third line"));
}

void TestLrcParser::keepsEmptyLinesThatCarryATimestamp() {
    // An empty stamped line is how LRC marks an instrumental stretch, so it
    // has to survive: it is what blanks the display between verses.
    const LrcParseResult result = parseLrc(QStringLiteral("[00:00.00]\n"
                                                          "[00:10.00]First line\n"
                                                          "[00:20.00]   \n"));

    QCOMPARE(result.document.lines().size(), 3);
    QVERIFY(result.document.lines().at(0).text.isEmpty());
    QCOMPARE(result.document.lines().at(1).text, QStringLiteral("First line"));
    QVERIFY(result.document.lines().at(2).text.isEmpty());
}

void TestLrcParser::readsMetadataTags() {
    const LrcParseResult result = parseLrc(QStringLiteral("[ti:First Song]\n"
                                                          "[ar:First Artist]\n"
                                                          "[al:Placeholder Album]\n"
                                                          "[by:Placeholder Author]\n"
                                                          "[00:01.00]First line\n"));

    QCOMPARE(result.metadata.title, QStringLiteral("First Song"));
    QCOMPARE(result.metadata.artist, QStringLiteral("First Artist"));
    QCOMPARE(result.metadata.album, QStringLiteral("Placeholder Album"));
    QCOMPARE(result.metadata.author, QStringLiteral("Placeholder Author"));
    QCOMPARE(result.document.lines().size(), 1);
}

void TestLrcParser::reportsTheOffsetTagWithoutApplyingIt() {
    const LrcParseResult result = parseLrc(QStringLiteral("[offset:+500]\n"
                                                          "[00:10.00]First line\n"));

    QVERIFY(result.metadata.hasOffset);
    QCOMPARE(result.metadata.offsetMs, 500);

    // The timestamp is untouched: whether the offset shifts lyrics earlier or
    // later is a decision for the offset chain, not for the parser.
    QCOMPARE(result.document.lines().at(0).timeMs, 10000);

    const LrcParseResult negative = parseLrc(QStringLiteral("[offset:-250]\n[00:10.00]First line"));
    QVERIFY(negative.metadata.hasOffset);
    QCOMPARE(negative.metadata.offsetMs, -250);

    const LrcParseResult absent = parseLrc(QStringLiteral("[00:10.00]First line"));
    QVERIFY(!absent.metadata.hasOffset);
    QCOMPARE(absent.metadata.offsetMs, 0);
}

void TestLrcParser::readsTheLengthTag() {
    const LrcParseResult result = parseLrc(QStringLiteral("[length:03:21]\n[00:01.00]First line"));
    QCOMPARE(result.metadata.lengthMs, 201000);
}

void TestLrcParser::acceptsEveryLineEnding() {
    const LrcParseResult unix = parseLrc(QStringLiteral("[00:01.00]First line\n[00:02.00]Second"));
    const LrcParseResult windows =
        parseLrc(QStringLiteral("[00:01.00]First line\r\n[00:02.00]Second"));
    const LrcParseResult classicMac =
        parseLrc(QStringLiteral("[00:01.00]First line\r[00:02.00]Second"));

    QCOMPARE(unix.document.lines().size(), 2);
    QCOMPARE(windows.document, unix.document);
    QCOMPARE(classicMac.document, unix.document);
}

void TestLrcParser::fallsBackToPlainLyricsWithoutTimestamps() {
    const LrcParseResult result = parseLrc(QStringLiteral("First line\n"
                                                          "Second line\n"
                                                          "\n"
                                                          "Third line\n"));

    QCOMPARE(result.document.kind(), LyricsKind::Plain);
    QCOMPARE(result.document.plainText(), QStringLiteral("First line\nSecond line\nThird line"));
    QVERIFY(result.document.lines().isEmpty());
}

void TestLrcParser::dropsMetadataFromPlainLyrics() {
    const LrcParseResult result = parseLrc(QStringLiteral("[ti:First Song]\n"
                                                          "[ar:First Artist]\n"
                                                          "First line\n"
                                                          "Second line\n"));

    QCOMPARE(result.document.kind(), LyricsKind::Plain);
    QCOMPARE(result.document.plainText(), QStringLiteral("First line\nSecond line"));
    QCOMPARE(result.metadata.title, QStringLiteral("First Song"));
}

void TestLrcParser::rejectsMalformedTimestamps_data() {
    QTest::addColumn<QString>("input");

    QTest::newRow("seconds out of range") << QStringLiteral("[00:75.00]First line");
    QTest::newRow("letters") << QStringLiteral("[ab:cd.ef]First line");
    QTest::newRow("missing seconds") << QStringLiteral("[00:]First line");
    QTest::newRow("missing minutes") << QStringLiteral("[:30.00]First line");
    QTest::newRow("negative") << QStringLiteral("[-1:30.00]First line");
    QTest::newRow("empty tag") << QStringLiteral("[]First line");
}

void TestLrcParser::rejectsMalformedTimestamps() {
    QFETCH(QString, input);

    // Nothing recognisable as a timestamp means the file is not synced. It
    // must not turn into a line at an invented time.
    const LrcParseResult result = parseLrc(input);
    QVERIFY(result.document.lines().isEmpty());
}

void TestLrcParser::survivesGarbage_data() {
    QTest::addColumn<QString>("input");

    QTest::newRow("unterminated bracket") << QStringLiteral("[00:01.00First line");
    QTest::newRow("only brackets") << QStringLiteral("[[[]]]");
    QTest::newRow("nul and control characters")
        << QStringLiteral("[00:01.00]First\tline\n\x01\x02\n[00:02.00]Second line");
    QTest::newRow("very long line")
        << QStringLiteral("[00:01.00]") + QString(100000, QLatin1Char('x'));
    QTest::newRow("huge numbers") << QStringLiteral("[99999999999999999999:30.00]First line");
    QTest::newRow("whitespace only") << QStringLiteral("   \n\t\n  ");
}

void TestLrcParser::survivesGarbage() {
    QFETCH(QString, input);

    // The only requirement here is that nothing crashes or hangs and that the
    // result is a document the rest of the application can handle.
    const LrcParseResult result = parseLrc(input);
    QVERIFY(result.document.kind() == LyricsKind::None ||
            result.document.kind() == LyricsKind::Synced ||
            result.document.kind() == LyricsKind::Plain);
}

void TestLrcParser::keepsBracketsInsideTheText() {
    const LrcParseResult result = parseLrc(QStringLiteral("[00:01.00]First line [with brackets]"));

    QCOMPARE(result.document.lines().size(), 1);
    QCOMPARE(result.document.lines().at(0).text, QStringLiteral("First line [with brackets]"));
}

void TestLrcParser::returnsAnEmptyDocumentForEmptyInput() {
    QCOMPARE(parseLrc(QString{}).document.kind(), LyricsKind::None);
    QCOMPARE(parseLrc(QStringLiteral("\n\n\n")).document.kind(), LyricsKind::None);
}

QTEST_GUILESS_MAIN(TestLrcParser)

#include "tst_lrc_parser.moc"
