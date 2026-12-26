#include "core/enums.h"
#include "core/fake_clock.h"
#include "core/lyrics_document.h"
#include "core/lyrics_line.h"
#include "core/lyrics_result.h"
#include "core/manual_offset_provider.h"
#include "core/monotonic_clock.h"
#include "core/playback_clock.h"
#include "core/sync_engine.h"
#include "core/track_info.h"

#include <QList>
#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace lw::core;

namespace {

LyricsResult syncedLyrics() {
    LyricsResult result;
    result.document = LyricsDocument::synced({
        {10000, QStringLiteral("First line")},
        {20000, QStringLiteral("Second line")},
        {30000, QStringLiteral("Third line")},
        {40000, QStringLiteral("Fourth line")},
    });
    result.providerId = QStringLiteral("test");
    return result;
}

LyricsResult plainLyrics() {
    LyricsResult result;
    result.document = LyricsDocument::plain(QStringLiteral("First line\nSecond line"));
    result.providerId = QStringLiteral("test");
    return result;
}

TrackInfo makeTrack(const QString& title) {
    TrackInfo track;
    track.title = title;
    track.artist = QStringLiteral("First Artist");
    track.durationMs = 180000;
    return track;
}

}  // namespace

class TestSyncEngine : public QObject {
    Q_OBJECT

private slots:
    void init();

    void startsWithNoLineAndNothingScheduled();
    void reportsLyricsAsReady();
    void reportsMissingLyricsAsUnavailable();
    void findsTheActiveLineForAPositionInTheMiddle();
    void reportsNoLineBeforeTheFirstTimestamp();
    void staysOnTheLastLineToTheEnd();
    void schedulesOneWakeUpForTheNextLineOnly();
    void doesNotScheduleWhilePaused();
    void stillPicksTheRightLineWhilePaused();
    void reschedulesAfterASeek();
    void appliesTheLeadTime();
    void appliesTheOffset();
    void saysHowFarAheadTheWordsAre();
    void reschedulesWhenTheOffsetChanges();
    void reportsEachLineOnlyOnce();
    void keepsTheLineWhereThePlayerPutsItselfRight();
    void doesNotScheduleForPlainLyrics();
    void doesNotScheduleWithoutLyrics();
    void aNewTrackDropsTheLyricsWithoutReportingFailure();
    void clearLyricsReportsFailure();
    void followsTheMusicInRealTime();

private:
    std::unique_ptr<FakeClock> m_clock;
    std::unique_ptr<PlaybackClock> m_playback;
    std::unique_ptr<SyncEngine> m_engine;

    // Moves time on and feeds the engine the kind of sample a media source
    // would, which is what makes it recompute.
    void playTo(qint64 positionMs) {
        const qint64 currentMs = m_playback->positionMs();
        m_clock->advanceMs(positionMs > currentMs ? positionMs - currentMs : 0);
        m_playback->applySample(positionMs, m_clock->nowMs());
    }
};

void TestSyncEngine::init() {
    m_clock = std::make_unique<FakeClock>(1'000'000);
    m_playback = std::make_unique<PlaybackClock>(*m_clock);
    m_engine = std::make_unique<SyncEngine>(*m_playback);

    // Most tests want the plain relationship between position and timestamp;
    // the lead time has a test of its own.
    m_engine->setLeadTimeMs(0);
    m_engine->setTrack(makeTrack(QStringLiteral("First Song")));
}

void TestSyncEngine::startsWithNoLineAndNothingScheduled() {
    QCOMPARE(m_engine->activeLineIndex(), SyncEngine::kNoLine);
    QCOMPARE(m_engine->msUntilNextLine(), -1);
    QCOMPARE(m_engine->leadTimeMs(), 0);
    QVERIFY(m_engine->document().isEmpty());
}

void TestSyncEngine::reportsLyricsAsReady() {
    QSignalSpy readySpy(m_engine.get(), &SyncEngine::lyricsReady);
    QSignalSpy unavailableSpy(m_engine.get(), &SyncEngine::lyricsUnavailable);
    QVERIFY(readySpy.isValid());

    m_engine->setLyrics(syncedLyrics());

    QCOMPARE(readySpy.count(), 1);
    QCOMPARE(unavailableSpy.count(), 0);
    QCOMPARE(readySpy.at(0).at(0).value<LyricsDocument>().lines().size(), 4);
    QCOMPARE(m_engine->document().kind(), LyricsKind::Synced);
}

void TestSyncEngine::reportsMissingLyricsAsUnavailable() {
    QSignalSpy readySpy(m_engine.get(), &SyncEngine::lyricsReady);
    QSignalSpy unavailableSpy(m_engine.get(), &SyncEngine::lyricsUnavailable);

    m_engine->setLyrics(LyricsResult::notFound(QStringLiteral("test")));

    QCOMPARE(readySpy.count(), 0);
    QCOMPARE(unavailableSpy.count(), 1);
    QCOMPARE(m_engine->activeLineIndex(), SyncEngine::kNoLine);
    QCOMPARE(m_engine->msUntilNextLine(), -1);
}

void TestSyncEngine::findsTheActiveLineForAPositionInTheMiddle() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());

    playTo(25000);
    QCOMPARE(m_engine->activeLineIndex(), 1);

    playTo(30000);
    QCOMPARE(m_engine->activeLineIndex(), 2);

    playTo(39999);
    QCOMPARE(m_engine->activeLineIndex(), 2);
}

void TestSyncEngine::reportsNoLineBeforeTheFirstTimestamp() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());

    playTo(500);
    QCOMPARE(m_engine->activeLineIndex(), SyncEngine::kNoLine);

    // The wake-up is still scheduled for the first line.
    QCOMPARE(m_engine->msUntilNextLine(), 9500);
}

void TestSyncEngine::staysOnTheLastLineToTheEnd() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());

    playTo(120000);
    QCOMPARE(m_engine->activeLineIndex(), 3);

    // Nothing follows the last line, so the engine stops waking up entirely.
    QCOMPARE(m_engine->msUntilNextLine(), -1);
}

void TestSyncEngine::schedulesOneWakeUpForTheNextLineOnly() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());

    playTo(12000);
    QCOMPARE(m_engine->activeLineIndex(), 0);

    // 8 s until the second line, and nothing in between: the whole point of
    // scheduling rather than ticking.
    QVERIFY(m_engine->msUntilNextLine() > 7000);
    QVERIFY(m_engine->msUntilNextLine() <= 8000);
}

void TestSyncEngine::doesNotScheduleWhilePaused() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());
    playTo(12000);
    QVERIFY(m_engine->msUntilNextLine() > 0);

    m_playback->setPlaybackState(PlaybackState::Paused);
    QCOMPARE(m_engine->msUntilNextLine(), -1);

    m_playback->setPlaybackState(PlaybackState::Playing);
    QVERIFY(m_engine->msUntilNextLine() > 0);
}

void TestSyncEngine::stillPicksTheRightLineWhilePaused() {
    m_engine->setLyrics(syncedLyrics());
    m_playback->setPlaybackState(PlaybackState::Paused);
    m_playback->applySample(25000, m_clock->nowMs());

    QCOMPARE(m_engine->activeLineIndex(), 1);
    QCOMPARE(m_engine->msUntilNextLine(), -1);
}

void TestSyncEngine::reschedulesAfterASeek() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());

    playTo(12000);
    QCOMPARE(m_engine->activeLineIndex(), 0);

    QSignalSpy lineSpy(m_engine.get(), &SyncEngine::activeLineChanged);

    // Jumping to the end of the song takes the engine with it.
    m_playback->applySample(35000, m_clock->nowMs());
    QCOMPARE(m_engine->activeLineIndex(), 2);
    QCOMPARE(lineSpy.count(), 1);
    QCOMPARE(lineSpy.at(0).at(0).toInt(), 2);

    // And so does jumping back.
    m_playback->applySample(1000, m_clock->nowMs());
    QCOMPARE(m_engine->activeLineIndex(), SyncEngine::kNoLine);
}

void TestSyncEngine::appliesTheLeadTime() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());
    m_engine->setLeadTimeMs(SyncEngine::kDefaultLeadTimeMs);
    QCOMPARE(m_engine->leadTimeMs(), 150);

    // 100 ms before the second line, the lead time has already made it the
    // active one, so the view has time to finish scrolling.
    playTo(19900);
    QCOMPARE(m_engine->activeLineIndex(), 1);

    // 200 ms before it, it has not.
    playTo(0);
    m_playback->applySample(19800, m_clock->nowMs());
    QCOMPARE(m_engine->activeLineIndex(), 0);
}

void TestSyncEngine::appliesTheOffset() {
    ManualOffsetProvider offset;
    m_engine->setOffsetProvider(&offset);
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());

    playTo(20500);
    QCOMPARE(m_engine->activeLineIndex(), 1);

    // "The lyrics are a second early": pushing them later means the second
    // line is not due yet.
    offset.setOffsetMs(1000);
    QCOMPARE(m_engine->activeLineIndex(), 0);

    // And pulling them earlier brings a later line forward: at 20.5 s with a
    // ten second pull, the line stamped 30 s is the current one.
    offset.setOffsetMs(-10000);
    QCOMPARE(m_engine->activeLineIndex(), 2);
}

void TestSyncEngine::saysHowFarAheadTheWordsAre() {
    ManualOffsetProvider offset;
    QCOMPARE(m_engine->aheadMs(), m_engine->leadTimeMs());

    QSignalSpy spy(m_engine.get(), &SyncEngine::aheadChanged);
    m_engine->setOffsetProvider(&offset);
    QCOMPARE(spy.count(), 0);

    // Told of it with no song playing as well: the shift is there before the
    // words are.
    offset.setOffsetMs(1000);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(m_engine->aheadMs(), m_engine->leadTimeMs() - 1000);
    QCOMPARE(spy.first().first().toLongLong(), m_engine->aheadMs());
}

void TestSyncEngine::reschedulesWhenTheOffsetChanges() {
    ManualOffsetProvider offset;
    m_engine->setOffsetProvider(&offset);
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());

    playTo(12000);
    const qint64 before = m_engine->msUntilNextLine();
    QVERIFY(before > 0);

    offset.setOffsetMs(2000);
    QVERIFY(m_engine->msUntilNextLine() > before);
}

void TestSyncEngine::reportsEachLineOnlyOnce() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());

    QSignalSpy lineSpy(m_engine.get(), &SyncEngine::activeLineChanged);

    // Samples keep arriving once a second, but the line only changes four
    // times across the song.
    for (qint64 positionMs = 0; positionMs <= 45000; positionMs += 1000) {
        playTo(positionMs);
    }

    QCOMPARE(lineSpy.count(), 4);
    QCOMPARE(lineSpy.at(0).at(0).toInt(), 0);
    QCOMPARE(lineSpy.at(1).at(0).toInt(), 1);
    QCOMPARE(lineSpy.at(2).at(0).toInt(), 2);
    QCOMPARE(lineSpy.at(3).at(0).toInt(), 3);
}

void TestSyncEngine::keepsTheLineWhereThePlayerPutsItselfRight() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());
    playTo(20100);
    QCOMPARE(m_engine->activeLineIndex(), 1);

    // The second line, which begins at twenty seconds, came a little early.
    QSignalSpy lineSpy(m_engine.get(), &SyncEngine::activeLineChanged);
    m_playback->applySample(19700, m_clock->nowMs());
    QCOMPARE(m_playback->positionMs(), 19700);
    QCOMPARE(m_engine->activeLineIndex(), 1);
    QCOMPARE(lineSpy.count(), 0);

    // Taken back further than that, the song is on the line before.
    m_playback->applySample(18900, m_clock->nowMs());
    QCOMPARE(m_engine->activeLineIndex(), 0);
}

void TestSyncEngine::doesNotScheduleForPlainLyrics() {
    QSignalSpy readySpy(m_engine.get(), &SyncEngine::lyricsReady);
    m_playback->setPlaybackState(PlaybackState::Playing);

    m_engine->setLyrics(plainLyrics());

    QCOMPARE(readySpy.count(), 1);
    QCOMPARE(m_engine->document().kind(), LyricsKind::Plain);

    // Unsynced lyrics are shown as a block: there is no line to become active
    // and nothing to wake up for.
    playTo(25000);
    QCOMPARE(m_engine->activeLineIndex(), SyncEngine::kNoLine);
    QCOMPARE(m_engine->msUntilNextLine(), -1);
}

void TestSyncEngine::doesNotScheduleWithoutLyrics() {
    m_playback->setPlaybackState(PlaybackState::Playing);

    playTo(25000);
    QCOMPARE(m_engine->msUntilNextLine(), -1);
    QCOMPARE(m_engine->activeLineIndex(), SyncEngine::kNoLine);
}

void TestSyncEngine::aNewTrackDropsTheLyricsWithoutReportingFailure() {
    m_playback->setPlaybackState(PlaybackState::Playing);
    m_engine->setLyrics(syncedLyrics());
    playTo(25000);
    QCOMPARE(m_engine->activeLineIndex(), 1);

    QSignalSpy unavailableSpy(m_engine.get(), &SyncEngine::lyricsUnavailable);
    QSignalSpy lineSpy(m_engine.get(), &SyncEngine::activeLineChanged);

    m_engine->setTrack(makeTrack(QStringLiteral("Second Song")));

    // The lookup for the new song is still on its way, so this is not a
    // failure, but the previous song's lines must stop being current.
    QCOMPARE(unavailableSpy.count(), 0);
    QVERIFY(m_engine->document().isEmpty());
    QCOMPARE(m_engine->activeLineIndex(), SyncEngine::kNoLine);
    QCOMPARE(lineSpy.count(), 1);
    QCOMPARE(m_engine->msUntilNextLine(), -1);
}

void TestSyncEngine::clearLyricsReportsFailure() {
    m_engine->setLyrics(syncedLyrics());

    QSignalSpy unavailableSpy(m_engine.get(), &SyncEngine::lyricsUnavailable);
    m_engine->clearLyrics();

    QCOMPARE(unavailableSpy.count(), 1);
    QVERIFY(m_engine->document().isEmpty());
}

void TestSyncEngine::followsTheMusicInRealTime() {
    // Everything above drives the engine by hand. This one lets the single
    // shot timer do the work against a real clock, which is the only way to
    // show that the scheduling actually fires on its own.
    const MonotonicClock clock;
    PlaybackClock playback(clock);
    SyncEngine engine(playback);
    engine.setLeadTimeMs(0);

    LyricsResult result;
    result.document = LyricsDocument::synced({
        {60, QStringLiteral("First line")},
        {140, QStringLiteral("Second line")},
        {220, QStringLiteral("Third line")},
    });

    QSignalSpy lineSpy(&engine, &SyncEngine::activeLineChanged);
    QVERIFY(lineSpy.isValid());

    playback.setPlaybackState(PlaybackState::Playing);
    playback.applySample(0, clock.nowMs());
    engine.setLyrics(result);

    // No further samples are fed in: every change below comes from the
    // engine's own wake-ups.
    QVERIFY(lineSpy.wait(2000));
    while (lineSpy.count() < 3 && lineSpy.wait(2000)) {
    }

    QCOMPARE(lineSpy.count(), 3);
    QCOMPARE(lineSpy.at(0).at(0).toInt(), 0);
    QCOMPARE(lineSpy.at(1).at(0).toInt(), 1);
    QCOMPARE(lineSpy.at(2).at(0).toInt(), 2);
    QCOMPARE(engine.activeLineIndex(), 2);
    QCOMPARE(engine.msUntilNextLine(), -1);
}

QTEST_GUILESS_MAIN(TestSyncEngine)

#include "tst_sync_engine.moc"
