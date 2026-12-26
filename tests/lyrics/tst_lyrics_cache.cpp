#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/lyrics_result.h"
#include "lyrics/lyrics_cache.h"
#include "lyrics/title_normalizer.h"

#include <QObject>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace lw;
using lyrics::LyricsCache;
using lyrics::NormalizedTrack;

namespace {

constexpr qint64 kNow = 1'700'000'000'000;

NormalizedTrack makeTrack(const QString& title = QStringLiteral("First Song"),
                          qint64 durationMs = 180000) {
    NormalizedTrack track;
    track.title = title;
    track.artist = QStringLiteral("First Artist");
    track.album = QStringLiteral("Placeholder Album");
    track.durationMs = durationMs;
    return track;
}

core::LyricsResult syncedResult() {
    core::LyricsResult result;
    result.document = core::LyricsDocument::synced({
        {1000, QStringLiteral("First line")},
        {5000, QStringLiteral("[Second] line")},
        {9000, QString{}},
    });
    result.providerId = QStringLiteral("lrclib");
    return result;
}

core::LyricsResult plainResult() {
    core::LyricsResult result;
    result.document = core::LyricsDocument::plain(QStringLiteral("First line\nSecond line"));
    result.providerId = QStringLiteral("lrclib");
    return result;
}

}  // namespace

class TestLyricsCache : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void opensInMemory();
    void missesWhenEmpty();
    void storesAndReturnsSyncedLyrics();
    void storesAndReturnsPlainLyrics();
    void keepsTextThatLooksLikeATimestampTag();
    void keepsTheDurationMismatchFlag();

    void returnsARecordOfNothingFound();
    void forgetsARecordOfNothingFoundAfterTheTtl();
    void forgetsASongNotPlayedForAWeek();
    void startsTheWeekOverWithEachPlay();
    void leavesNoWordsOfAForgottenSongInTheFile();

    void marksPlainWordsForRecheckingOnceTheyAreOld();
    void doesNotMarkFreshPlainWords();
    void doesNotMarkFreshSyncedWords();
    void asksAgainForTheTimesOfTheWords();
    void stillReturnsPlainWordsThatAreDueARecheck();

    void matchesADurationWithinTolerance();
    void treatsADifferentDurationAsADifferentRecording();
    void matchesWhenTheDurationIsUnknown();
    void doesNotAnswerAnUnknownDurationWithWordsThatDidNotFit();

    void ignoresCaseAndSpacingInKeys();
    void replacesAnEntryForTheSameTrack();
    void clearEmptiesEverything();
    void doesNothingWithoutATitle();
    void bringsAnOlderFileUpToDate();
    void asksOnceMoreAboutWhatWasKeptWithoutTimes();

private:
    std::unique_ptr<LyricsCache> m_cache;
};

void TestLyricsCache::init() {
    m_cache = std::make_unique<LyricsCache>();
    QVERIFY(m_cache->open(QStringLiteral(":memory:")));
}

void TestLyricsCache::cleanup() {
    m_cache.reset();
}

void TestLyricsCache::opensInMemory() {
    QVERIFY(m_cache->isOpen());
    QCOMPARE(m_cache->entryCount(), 0);
}

void TestLyricsCache::missesWhenEmpty() {
    QVERIFY(!m_cache->lookup(makeTrack(), kNow).has_value());
}

void TestLyricsCache::storesAndReturnsSyncedLyrics() {
    m_cache->store(makeTrack(), syncedResult(), kNow);
    QCOMPARE(m_cache->entryCount(), 1);

    const auto entry = m_cache->lookup(makeTrack(), kNow);
    QVERIFY(entry.has_value());
    QVERIFY(entry->result.found());
    QCOMPARE(entry->result.kind(), core::LyricsKind::Synced);
    QCOMPARE(entry->result.document.lines().size(), 3);
    QCOMPARE(entry->result.document.lines().at(0).timeMs, 1000);
    QCOMPARE(entry->result.document.lines().at(0).text, QStringLiteral("First line"));
    QCOMPARE(entry->result.providerId, QStringLiteral("lrclib"));
}

void TestLyricsCache::storesAndReturnsPlainLyrics() {
    m_cache->store(makeTrack(), plainResult(), kNow);

    const auto entry = m_cache->lookup(makeTrack(), kNow);
    QVERIFY(entry.has_value());
    QCOMPARE(entry->result.kind(), core::LyricsKind::Plain);
    QCOMPARE(entry->result.document.plainText(), QStringLiteral("First line\nSecond line"));
}

void TestLyricsCache::keepsTextThatLooksLikeATimestampTag() {
    m_cache->store(makeTrack(), syncedResult(), kNow);

    // A line beginning with a bracket survives the round trip. Storing LRC
    // text would have lost it, because reading it back would take the bracket
    // for a tag.
    const auto entry = m_cache->lookup(makeTrack(), kNow);
    QVERIFY(entry.has_value());
    QCOMPARE(entry->result.document.lines().at(1).text, QStringLiteral("[Second] line"));
    QVERIFY(entry->result.document.lines().at(2).text.isEmpty());
}

void TestLyricsCache::keepsTheDurationMismatchFlag() {
    core::LyricsResult result = syncedResult();
    result.durationMismatch = true;
    m_cache->store(makeTrack(), result, kNow);

    const auto entry = m_cache->lookup(makeTrack(), kNow);
    QVERIFY(entry.has_value());
    QVERIFY(entry->result.durationMismatch);
}

void TestLyricsCache::returnsARecordOfNothingFound() {
    m_cache->store(makeTrack(), core::LyricsResult::notFound(QStringLiteral("lrclib")), kNow);

    const auto entry = m_cache->lookup(makeTrack(), kNow);
    QVERIFY(entry.has_value());
    QVERIFY(!entry->result.found());
}

void TestLyricsCache::forgetsARecordOfNothingFoundAfterTheTtl() {
    m_cache->store(makeTrack(), core::LyricsResult::notFound(QStringLiteral("lrclib")), kNow);

    const qint64 almostExpired = kNow + LyricsCache::kNotFoundTtlMs - 1;
    QVERIFY(m_cache->lookup(makeTrack(), almostExpired).has_value());

    // Past the week, the service is worth asking again: lyrics may have been
    // added in the meantime.
    const qint64 expired = kNow + LyricsCache::kNotFoundTtlMs;
    QVERIFY(!m_cache->lookup(makeTrack(), expired).has_value());
}

void TestLyricsCache::forgetsASongNotPlayedForAWeek() {
    const NormalizedTrack played = makeTrack(QStringLiteral("Second Song"));
    m_cache->store(makeTrack(), syncedResult(), kNow);
    m_cache->store(played, syncedResult(), kNow + 1);

    m_cache->forgetUnplayed(kNow + LyricsCache::kUnplayedMs - 1);
    QCOMPARE(m_cache->entryCount(), 2);

    // Gone from the table and not only passed over, and without anything
    // having to be looked up; one played a moment later is not.
    m_cache->forgetUnplayed(kNow + LyricsCache::kUnplayedMs);
    QCOMPARE(m_cache->entryCount(), 1);
    QVERIFY(m_cache->lookup(played, kNow + LyricsCache::kUnplayedMs).has_value());

    // Looking another song up does it too.
    m_cache->store(makeTrack(), syncedResult(), kNow);
    QVERIFY(m_cache->lookup(played, kNow + LyricsCache::kUnplayedMs).has_value());
    QCOMPARE(m_cache->entryCount(), 1);
}

void TestLyricsCache::startsTheWeekOverWithEachPlay() {
    m_cache->store(makeTrack(), syncedResult(), kNow);

    // Played every six days it is there for good, long after it was stored.
    const qint64 sixDays = LyricsCache::kUnplayedMs / 7 * 6;
    qint64 now = kNow;
    for (int play = 0; play < 10; ++play) {
        now += sixDays;
        QVERIFY(m_cache->lookup(makeTrack(), now).has_value());
    }
    QVERIFY(!m_cache->lookup(makeTrack(), now + LyricsCache::kUnplayedMs).has_value());
    QCOMPARE(m_cache->entryCount(), 0);
}

void TestLyricsCache::leavesNoWordsOfAForgottenSongInTheFile() {
    const QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("cache.sqlite"));
    const auto holdsTheWords = [&path] {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) && file.readAll().contains("Second line");
    };

    LyricsCache cache;
    QVERIFY(cache.open(path));
    cache.store(makeTrack(), plainResult(), kNow);
    QVERIFY(holdsTheWords());
    cache.forgetUnplayed(kNow + LyricsCache::kUnplayedMs);
    QVERIFY(!holdsTheWords());

    cache.store(makeTrack(), plainResult(), kNow);
    QVERIFY(holdsTheWords());
    cache.clear();
    QVERIFY(!holdsTheWords());
}

void TestLyricsCache::marksPlainWordsForRecheckingOnceTheyAreOld() {
    m_cache->store(makeTrack(), plainResult(), kNow);

    // Services gain timed versions of songs they already had, and asking
    // again is the only way to find out.
    const auto entry = m_cache->lookup(makeTrack(), kNow + LyricsCache::kPlainRecheckMs);

    QVERIFY(entry.has_value());
    QVERIFY(entry->worthRechecking);
}

void TestLyricsCache::doesNotMarkFreshPlainWords() {
    m_cache->store(makeTrack(), plainResult(), kNow);

    const auto entry = m_cache->lookup(makeTrack(), kNow + LyricsCache::kPlainRecheckMs - 1);

    QVERIFY(entry.has_value());
    QVERIFY(!entry->worthRechecking);
}

void TestLyricsCache::doesNotMarkFreshSyncedWords() {
    m_cache->store(makeTrack(), syncedResult(), kNow);

    // Good enough not to go back for as often as plain words.
    const auto entry = m_cache->lookup(makeTrack(), kNow + 2 * LyricsCache::kPlainRecheckMs);

    QVERIFY(entry.has_value());
    QVERIFY(!entry->worthRechecking);
}

void TestLyricsCache::asksAgainForTheTimesOfTheWords() {
    core::LyricsResult timed = syncedResult();
    QList<core::LyricsLine> lines = timed.document.lines();
    lines.first().words = {{lines.first().timeMs, lines.first().timeMs + 400, lines.first().text}};
    timed.document = core::LyricsDocument::synced(lines);

    const NormalizedTrack byTheLine = makeTrack(QStringLiteral("First Song"));
    const NormalizedTrack byTheWord = makeTrack(QStringLiteral("Second Song"));
    m_cache->store(byTheLine, syncedResult(), kNow);
    m_cache->store(byTheWord, timed, kNow);

    // Played every few days, so that neither is forgotten meanwhile.
    for (qint64 at = kNow; at < kNow + LyricsCache::kLinesRecheckMs; at += LyricsCache::kPlainRecheckMs) {
        const auto entry = m_cache->lookup(byTheLine, at);
        QVERIFY(entry.has_value() && !entry->worthRechecking);
        QVERIFY(m_cache->lookup(byTheWord, at).has_value());
    }

    const auto line = m_cache->lookup(byTheLine, kNow + LyricsCache::kLinesRecheckMs);
    QVERIFY(line.has_value() && line->worthRechecking);

    // Words timed one by one are the best answer there is.
    const auto word = m_cache->lookup(byTheWord, kNow + LyricsCache::kLinesRecheckMs);
    QVERIFY(word.has_value() && !word->worthRechecking);
    QVERIFY(word->result.document.hasWordTimes());
}

void TestLyricsCache::stillReturnsPlainWordsThatAreDueARecheck() {
    m_cache->store(makeTrack(), plainResult(), kNow);

    const auto entry = m_cache->lookup(makeTrack(), kNow + 2 * LyricsCache::kPlainRecheckMs);

    // The flag asks for another look; it does not throw away what is here.
    // Whoever acts on it has to be able to fall back on this.
    QVERIFY(entry.has_value());
    QVERIFY(entry->result.found());
    QCOMPARE(entry->result.kind(), core::LyricsKind::Plain);
}

void TestLyricsCache::matchesADurationWithinTolerance() {
    m_cache->store(makeTrack(QStringLiteral("First Song"), 180000), syncedResult(), kNow);

    QVERIFY(m_cache->lookup(makeTrack(QStringLiteral("First Song"), 181500), kNow).has_value());
    QVERIFY(m_cache->lookup(makeTrack(QStringLiteral("First Song"), 178500), kNow).has_value());
}

void TestLyricsCache::treatsADifferentDurationAsADifferentRecording() {
    m_cache->store(makeTrack(QStringLiteral("First Song"), 180000), syncedResult(), kNow);

    // A live version twice the length is a different recording, and its
    // lyrics would scroll wrong.
    QVERIFY(!m_cache->lookup(makeTrack(QStringLiteral("First Song"), 360000), kNow).has_value());
}

// Kept for a length that was not this song's: Spotify gives the last song's now and then.
void TestLyricsCache::doesNotAnswerAnUnknownDurationWithWordsThatDidNotFit() {
    core::LyricsResult result = syncedResult();
    result.durationMismatch = true;
    NormalizedTrack track = makeTrack();
    m_cache->store(track, result, kNow);

    track.durationMs = 0;
    QVERIFY(!m_cache->lookup(track, kNow).has_value());
}

void TestLyricsCache::matchesWhenTheDurationIsUnknown() {
    m_cache->store(makeTrack(QStringLiteral("First Song"), 180000), syncedResult(), kNow);

    // Players often report no duration at all; it is no reason to miss.
    QVERIFY(m_cache->lookup(makeTrack(QStringLiteral("First Song"), 0), kNow).has_value());
}

void TestLyricsCache::ignoresCaseAndSpacingInKeys() {
    m_cache->store(makeTrack(), syncedResult(), kNow);

    NormalizedTrack different = makeTrack();
    different.title = QStringLiteral("FIRST   song");
    different.artist = QStringLiteral("first artist");

    QVERIFY(m_cache->lookup(different, kNow).has_value());
    QCOMPARE(m_cache->entryCount(), 1);
}

void TestLyricsCache::replacesAnEntryForTheSameTrack() {
    m_cache->store(makeTrack(), plainResult(), kNow);
    m_cache->store(makeTrack(), syncedResult(), kNow);

    QCOMPARE(m_cache->entryCount(), 1);
    QCOMPARE(m_cache->lookup(makeTrack(), kNow)->result.kind(), core::LyricsKind::Synced);
}

void TestLyricsCache::clearEmptiesEverything() {
    m_cache->store(makeTrack(QStringLiteral("First Song")), syncedResult(), kNow);
    m_cache->store(makeTrack(QStringLiteral("Second Song")), syncedResult(), kNow);
    QCOMPARE(m_cache->entryCount(), 2);

    m_cache->clear();
    QCOMPARE(m_cache->entryCount(), 0);
    QVERIFY(!m_cache->lookup(makeTrack(QStringLiteral("Second Song")), kNow).has_value());
}

void TestLyricsCache::doesNothingWithoutATitle() {
    NormalizedTrack nameless;
    nameless.artist = QStringLiteral("First Artist");

    m_cache->store(nameless, syncedResult(), kNow);
    QCOMPARE(m_cache->entryCount(), 0);
    QVERIFY(!m_cache->lookup(nameless, kNow).has_value());
}

void TestLyricsCache::bringsAnOlderFileUpToDate() {
    const QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("cache.sqlite"));

    core::LyricsResult fromNetEase = syncedResult();
    fromNetEase.providerId = QStringLiteral("netease");

    const NormalizedTrack kept = makeTrack(QStringLiteral("First Song"));
    const NormalizedTrack gone = makeTrack(QStringLiteral("Second Song"));

    {
        LyricsCache cache;
        QVERIFY(cache.open(path));
        cache.store(kept, syncedResult(), kNow);
        cache.store(gone, fromNetEase, kNow);
        QCOMPARE(cache.entryCount(), 2);
    }

    // As the version before this one left it.
    {
        QSqlDatabase database =
            QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("older"));
        database.setDatabaseName(path);
        QVERIFY(database.open());
        QSqlQuery query(database);
        QVERIFY2(query.exec(QStringLiteral("PRAGMA user_version = 1")),
                 qPrintable(query.lastError().text()));
        QVERIFY2(query.exec(QStringLiteral("ALTER TABLE lyrics DROP COLUMN played_at_ms")),
                 qPrintable(query.lastError().text()));
        // Chosen by hand, and so kept for good.
        QVERIFY2(query.exec(QStringLiteral(
                     "ALTER TABLE lyrics ADD COLUMN is_override INTEGER NOT NULL DEFAULT 1")),
                 qPrintable(query.lastError().text()));
        query.finish();
        database.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("older"));

    LyricsCache cache;
    QVERIFY(cache.open(path));
    QCOMPARE(cache.entryCount(), 1);
    // Nobody noted when its songs were played, so their week starts with this.
    const qint64 now = kNow + 10 * LyricsCache::kUnplayedMs;
    cache.forgetUnplayed(now);
    QVERIFY(!cache.lookup(gone, now).has_value());
    QCOMPARE(cache.entryCount(), 1);
    const qint64 lastPlay = now + LyricsCache::kUnplayedMs - 1;
    // Found before anybody read the times of the words, and so asked about
    // again.
    const auto entry = cache.lookup(kept, lastPlay);
    QVERIFY(entry.has_value() && entry->worthRechecking);

    // A song like any other from then on, and new ones can be written.
    cache.forgetUnplayed(lastPlay + LyricsCache::kUnplayedMs);
    QCOMPARE(cache.entryCount(), 0);
    cache.store(kept, syncedResult(), lastPlay);
    QCOMPARE(cache.entryCount(), 1);
}

void TestLyricsCache::asksOnceMoreAboutWhatWasKeptWithoutTimes() {
    const QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("cache.sqlite"));

    const NormalizedTrack timed = makeTrack(QStringLiteral("First Song"));
    const NormalizedTrack untimed = makeTrack(QStringLiteral("Second Song"));
    const NormalizedTrack notFound = makeTrack(QStringLiteral("Third Song"));

    {
        LyricsCache cache;
        QVERIFY(cache.open(path));
        cache.store(timed, syncedResult(), kNow);
        cache.store(untimed, plainResult(), kNow);
        cache.store(notFound, core::LyricsResult::notFound(QStringLiteral("lrclib")), kNow);
        QVERIFY(cache.lookup(notFound, kNow).has_value());
    }

    // As the version before a timed one was searched for left it.
    {
        QSqlDatabase database =
            QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("older"));
        database.setDatabaseName(path);
        QVERIFY(database.open());
        QSqlQuery query(database);
        QVERIFY2(query.exec(QStringLiteral("PRAGMA user_version = 5")),
                 qPrintable(query.lastError().text()));
        query.finish();
        database.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("older"));

    LyricsCache cache;
    QVERIFY(cache.open(path));
    QVERIFY(!cache.lookup(notFound, kNow).has_value());

    // The words are still there to fall back on.
    const auto kept = cache.lookup(untimed, kNow);
    QVERIFY(kept.has_value());
    QVERIFY(kept->result.found());
    QVERIFY(kept->worthRechecking);

    const auto good = cache.lookup(timed, kNow);
    QVERIFY(good.has_value());
    QVERIFY(!good->worthRechecking);
}

QTEST_GUILESS_MAIN(TestLyricsCache)

#include "tst_lyrics_cache.moc"
