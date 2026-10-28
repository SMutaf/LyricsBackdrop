#include "core/fake_clock.h"
#include "core/lrc_parser.h"
#include "core/lyric_timing.h"
#include "core/lyrics_line.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QtGlobal>

using lw::core::FakeClock;
using lw::core::LyricsLine;
using lw::core::parseLrc;
using lw::core::sungFraction;
using lw::core::SungWord;
using lw::core::sungWords;
using lw::core::TimingRules;
using lw::core::wordAt;

namespace {

// Placeholder lines, never anybody's lyrics.
const QString kLine = QStringLiteral("First line of the placeholder song");

[[nodiscard]] QStringList textsOf(const QList<SungWord>& words) {
    QStringList texts;
    for (const SungWord& word : words) {
        texts.append(word.text);
    }
    return texts;
}

}  // namespace

class TestLyricTiming : public QObject {
    Q_OBJECT

private slots:
    void splitsALineIntoItsWords();
    void givesEveryWordARoomOfItsOwn();
    void leavesAGapBeforeTheNextLine();
    void givesALongerWordLongerToBeSung();
    void givesTheShortestWordSomethingToBeSeenIn();
    void doesNotStretchAVerseAcrossAnInstrumentalBreak();
    void timesTheLastLineWithNothingAfterIt();
    void hasNothingToSayAboutAnInstrumentalLine();

    void believesTheFileWhenItSaysWhenEachWordIsSung();
    void closesTheLastWordOfAFileThatDidNot();
    void readsWordTimingOutOfAnEnhancedFile();
    void readsALineWithNoWordTagsAsItAlwaysDid();
    void keepsAngleBracketsThatAreNotATime();

    void saysWhichWordIsBeingSung();
    void saysNothingIsBeingSungBeforeAndAfter();
    void fillsALineAcrossItsCharacters();
    void followsTheWordsAsTheClockMoves();
};

void TestLyricTiming::splitsALineIntoItsWords() {
    const QList<SungWord> words = sungWords(LyricsLine{1000, kLine}, 5000);

    QCOMPARE(textsOf(words),
             QStringList({QStringLiteral("First"),
                          QStringLiteral("line"),
                          QStringLiteral("of"),
                          QStringLiteral("the"),
                          QStringLiteral("placeholder"),
                          QStringLiteral("song")}));
}

void TestLyricTiming::givesEveryWordARoomOfItsOwn() {
    const QList<SungWord> words = sungWords(LyricsLine{1000, kLine}, 5000);
    QVERIFY(!words.isEmpty());

    // The line starts when the line starts, and nothing overlaps anything.
    QCOMPARE(words.first().startMs, 1000);

    for (int index = 0; index < words.size(); ++index) {
        QVERIFY2(words.at(index).endMs > words.at(index).startMs, qPrintable(words.at(index).text));

        if (index > 0) {
            QCOMPARE(words.at(index).startMs, words.at(index - 1).endMs);
        }
    }
}

void TestLyricTiming::leavesAGapBeforeTheNextLine() {
    const TimingRules rules;
    const QList<SungWord> words = sungWords(LyricsLine{1000, kLine}, 5000, rules);

    // Done before the next line arrives rather than exactly as it does.
    QVERIFY2(words.last().endMs <= 5000 - rules.trailingGapMs,
             qPrintable(QString::number(words.last().endMs)));
}

void TestLyricTiming::givesALongerWordLongerToBeSung() {
    const QList<SungWord> words = sungWords(LyricsLine{0, kLine}, 4000);

    const SungWord& shortWord = words.at(2);  // "of"
    const SungWord& longWord = words.at(4);   // "placeholder"

    QVERIFY2(longWord.endMs - longWord.startMs > (shortWord.endMs - shortWord.startMs) * 2,
             qPrintable(QString::number(longWord.endMs - longWord.startMs)));
}

void TestLyricTiming::givesTheShortestWordSomethingToBeSeenIn() {
    TimingRules rules;
    rules.shortestWordMs = 90;

    // Four words and almost no room at all: a line that arrives late still
    // arrives word by word rather than all at once.
    const QList<SungWord> words =
        sungWords(LyricsLine{0, QStringLiteral("One two three four")}, 150, rules);

    QCOMPARE(words.size(), 4);
    for (const SungWord& word : words) {
        QVERIFY2(word.endMs - word.startMs >= rules.shortestWordMs, qPrintable(word.text));
    }
}

void TestLyricTiming::doesNotStretchAVerseAcrossAnInstrumentalBreak() {
    // The next line is a minute away, because the band is playing.
    const QList<SungWord> words = sungWords(LyricsLine{0, kLine}, 60000);
    const qint64 taken = words.last().endMs - words.first().startMs;

    const TimingRules rules;
    QVERIFY2(taken <= rules.longestLineMs, qPrintable(QString::number(taken)));

    // And by the text as well: a few short words cannot take eight seconds
    // between them.
    const QList<SungWord> few = sungWords(LyricsLine{0, QStringLiteral("Just here")}, 60000);
    const qint64 fewTaken = few.last().endMs - few.first().startMs;

    QVERIFY2(fewTaken <= QStringLiteral("Just here").size() * rules.longestPerCharacterMs,
             qPrintable(QString::number(fewTaken)));
}

void TestLyricTiming::timesTheLastLineWithNothingAfterIt() {
    // Nothing says how long the last line lasts, so the text decides.
    const QList<SungWord> words = sungWords(LyricsLine{1000, kLine}, 0);

    QCOMPARE(words.size(), 6);
    QCOMPARE(words.first().startMs, 1000);
    QVERIFY(words.last().endMs > words.first().startMs);
}

void TestLyricTiming::hasNothingToSayAboutAnInstrumentalLine() {
    // A timestamp with no text is how a file marks a stretch with no words.
    QVERIFY(sungWords(LyricsLine{1000, QString()}, 5000).isEmpty());
    QVERIFY(sungWords(LyricsLine{1000, QStringLiteral("   ")}, 5000).isEmpty());
}

void TestLyricTiming::believesTheFileWhenItSaysWhenEachWordIsSung() {
    LyricsLine line{1000, QStringLiteral("One two three")};
    line.words = {SungWord{1000, 0, QStringLiteral("One")},
                  SungWord{1800, 0, QStringLiteral("two")},
                  SungWord{3000, 0, QStringLiteral("three")}};

    const QList<SungWord> words = sungWords(line, 5000);

    // Taken as given, not spread evenly: the file knows better than any
    // guess here could.
    QCOMPARE(words.size(), 3);
    QCOMPARE(words.at(0).startMs, 1000);
    QCOMPARE(words.at(0).endMs, 1800);
    QCOMPARE(words.at(1).startMs, 1800);
    QCOMPARE(words.at(1).endMs, 3000);
}

void TestLyricTiming::closesTheLastWordOfAFileThatDidNot() {
    LyricsLine line{1000, QStringLiteral("One two")};
    line.words = {SungWord{1000, 0, QStringLiteral("One")},
                  SungWord{1800, 0, QStringLiteral("two")}};

    const TimingRules rules;
    const QList<SungWord> words = sungWords(line, 5000, rules);

    QCOMPARE(words.last().endMs, 5000 - rules.trailingGapMs);

    // And with no line after it, the last word still ends some time.
    const QList<SungWord> last = sungWords(line, 0, rules);
    QVERIFY(last.last().endMs > last.last().startMs);
}

void TestLyricTiming::readsWordTimingOutOfAnEnhancedFile() {
    const QString file =
        QStringLiteral("[00:01.00] <00:01.00> First <00:01.60> line <00:02.40> here\n"
                       "[00:05.00] Second line\n");

    const QList<LyricsLine> lines = parseLrc(file).document.lines();
    QCOMPARE(lines.size(), 2);

    // The line reads as it always did, with the timing beside it rather
    // than in it.
    QCOMPARE(lines.first().text, QStringLiteral("First line here"));
    QCOMPARE(lines.first().words.size(), 3);
    QCOMPARE(lines.first().words.at(0).text, QStringLiteral("First"));
    QCOMPARE(lines.first().words.at(0).startMs, 1000);
    QCOMPARE(lines.first().words.at(1).startMs, 1600);
    QCOMPARE(lines.first().words.at(2).startMs, 2400);

    // Ends come from the word after, and the last from the next line.
    const QList<SungWord> words = sungWords(lines.first(), lines.at(1).timeMs);
    QCOMPARE(words.at(0).endMs, 1600);
    QCOMPARE(words.at(1).endMs, 2400);
    QVERIFY(words.at(2).endMs > 2400);
}

void TestLyricTiming::readsALineWithNoWordTagsAsItAlwaysDid() {
    const QList<LyricsLine> lines =
        parseLrc(QStringLiteral("[00:01.00]First line\n[00:05.00]Second line\n")).document.lines();

    QCOMPARE(lines.size(), 2);
    QCOMPARE(lines.first().text, QStringLiteral("First line"));
    QVERIFY(lines.first().words.isEmpty());
}

void TestLyricTiming::keepsAngleBracketsThatAreNotATime() {
    const QList<LyricsLine> lines =
        parseLrc(QStringLiteral("[00:01.00]A <loud> whisper\n")).document.lines();

    QCOMPARE(lines.size(), 1);
    QCOMPARE(lines.first().text, QStringLiteral("A <loud> whisper"));
    QVERIFY(lines.first().words.isEmpty());
}

void TestLyricTiming::saysWhichWordIsBeingSung() {
    const QList<SungWord> words =
        sungWords(LyricsLine{1000, QStringLiteral("One two three")}, 5000);

    QCOMPARE(wordAt(words, words.at(0).startMs), 0);
    QCOMPARE(wordAt(words, words.at(1).startMs + 1), 1);
    QCOMPARE(wordAt(words, words.at(2).endMs - 1), 2);
}

void TestLyricTiming::saysNothingIsBeingSungBeforeAndAfter() {
    const QList<SungWord> words =
        sungWords(LyricsLine{1000, QStringLiteral("One two three")}, 5000);

    QCOMPARE(wordAt(words, 0), -1);
    QCOMPARE(wordAt(words, words.last().endMs + 1), -1);
    QCOMPARE(wordAt({}, 1000), -1);
}

void TestLyricTiming::fillsALineAcrossItsCharacters() {
    const QList<SungWord> words =
        sungWords(LyricsLine{1000, QStringLiteral("One two three")}, 5000);

    QCOMPARE(sungFraction(words, 0), 0.0);
    QCOMPARE(sungFraction(words, words.last().endMs), 1.0);
    QCOMPARE(sungFraction({}, 2000), 0.0);

    // It only ever moves forwards, and it crosses each word while that word
    // is being sung rather than jumping at its end.
    qreal last = 0.0;
    bool partway = false;

    for (qint64 at = 1000; at <= words.last().endMs; at += 20) {
        const qreal done = sungFraction(words, at);
        QVERIFY2(done >= last, qPrintable(QString::number(at)));

        if (at > words.first().startMs && at < words.first().endMs) {
            partway = partway || (done > 0.0 && done < 1.0);
        }

        last = done;
    }

    QVERIFY2(partway, "the fill jumps from word to word");
}

void TestLyricTiming::followsTheWordsAsTheClockMoves() {
    FakeClock clock(1000);

    const LyricsLine line{1000, QStringLiteral("One two three")};
    const QList<SungWord> words = sungWords(line, 5000);

    // Walked the way the view walks it: a clock moving forwards, asked at
    // every frame which word is current.
    QList<int> seen;
    while (clock.nowMs() <= words.last().endMs) {
        const int index = wordAt(words, clock.nowMs());
        if (seen.isEmpty() || seen.last() != index) {
            seen.append(index);
        }
        clock.advanceMs(16);
    }

    QCOMPARE(seen, QList<int>({0, 1, 2}));
}

QTEST_MAIN(TestLyricTiming)
#include "tst_lyric_timing.moc"
