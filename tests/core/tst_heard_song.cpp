#include "core/heard_song.h"

#include <QObject>
#include <QTest>

using namespace lw::core;

// What a player says of its songs, in the orders Spotify and the browsers were
// heard to say it.
class TestHeardSong : public QObject {
    Q_OBJECT

private slots:
    void knowsTheFirstSongFromWhatWasSaidBeforeItsName();
    void takesTheLengthSaidJustBeforeTheName();
    void takesTheLengthSaidAfterTheName();
    void doesNotGiveASongTheLastOnesLength();
    void doesNotGiveOneLengthToTwoSongs();
    void knowsWhereTheNewSongIsFromBeforeItsName();
    void doesNotPutTheNewSongWhereTheLastOneWas();
    void remembersAWrongLengthWhereThePlayerIsTurnedToAgain();
    void knowsWhereASongIsThatBeganWhileNobodyListened();
};

void TestHeardSong::knowsTheFirstSongFromWhatWasSaidBeforeItsName() {
    HeardSong song;
    QVERIFY(!song.isNamed());

    song.hearTimeline(80000, 1000, 200000, 1050);
    song.hearName(true, 90000);

    QVERIFY(song.isNamed());
    QCOMPARE(song.durationMs(), 200000);
    QVERIFY(song.place().has_value());
    QCOMPARE(song.place()->positionMs, 80000);
    QCOMPARE(song.place()->sampledAtMs, 1000);
}

void TestHeardSong::takesTheLengthSaidJustBeforeTheName() {
    HeardSong song;
    song.hearTimeline(80000, 0, 306600, 0);
    song.hearName(true, 100);

    song.hearTimeline(0, 60000, 238587, 60000);
    song.hearName(true, 60900);
    QCOMPARE(song.durationMs(), 238587);
}

void TestHeardSong::takesTheLengthSaidAfterTheName() {
    HeardSong song;
    song.hearTimeline(80000, 0, 306600, 0);
    song.hearName(true, 100);

    song.hearName(true, 60000);
    QCOMPARE(song.durationMs(), 0);
    song.hearTimeline(1200, 61200, 238587, 61200);
    QCOMPARE(song.durationMs(), 238587);

    // Named once more, it is still the same song.
    song.hearName(false, 90000);
    QCOMPARE(song.durationMs(), 238587);
}

// Spotify gave a song of 163 seconds the 180.923 of the one before it, for as long as it
// was on.
void TestHeardSong::doesNotGiveASongTheLastOnesLength() {
    HeardSong song;
    song.hearTimeline(1000, 0, 180923, 0);
    song.hearName(true, 100);

    song.hearName(true, 100000);
    for (qint64 at = 100500; at < 160000; at += 4500) {
        song.hearTimeline(at - 100000, at, 180923, at);
        QCOMPARE(song.durationMs(), 0);
    }

    // Nor after saying nothing for a moment.
    song.hearTimeline(61000, 161000, 0, 161000);
    song.hearTimeline(62000, 162000, 180923, 162000);
    QCOMPARE(song.durationMs(), 0);
    song.hearTimeline(63000, 163000, 163020, 163000);
    QCOMPARE(song.durationMs(), 163020);
}

void TestHeardSong::doesNotGiveOneLengthToTwoSongs() {
    HeardSong song;
    song.hearTimeline(80000, 0, 306600, 0);
    song.hearName(true, 100);
    song.hearTimeline(0, 60000, 238587, 60000);
    song.hearName(true, 60500);
    QCOMPARE(song.durationMs(), 238587);

    // Passed over after a second.
    song.hearName(true, 61500);
    QCOMPARE(song.durationMs(), 0);
}

void TestHeardSong::knowsWhereTheNewSongIsFromBeforeItsName() {
    HeardSong song;
    song.hearTimeline(80000, 0, 306600, 0);
    song.hearName(true, 100);

    song.hearTimeline(140000, 60000, 306600, 60000);
    song.hearTimeline(300, 62000, 238587, 62000);
    song.hearName(true, 62900);
    QVERIFY(song.place().has_value());
    QCOMPARE(song.place()->positionMs, 300);
    QCOMPARE(song.place()->sampledAtMs, 62000);
}

void TestHeardSong::doesNotPutTheNewSongWhereTheLastOneWas() {
    HeardSong song;
    song.hearTimeline(80000, 0, 306600, 0);
    song.hearName(true, 100);

    // Stopped for a while and gone on with, which is no other place.
    song.hearTimeline(110000, 60000, 306600, 60000);
    song.hearName(true, 60500);
    QVERIFY(!song.place().has_value());

    song.hearTimeline(700, 61200, 238587, 61200);
    QVERIFY(song.place().has_value());
    QCOMPARE(song.place()->positionMs, 700);
}

// Windows makes a player's session anew now and then, and a video in the browser is turned
// to and away from again.
void TestHeardSong::remembersAWrongLengthWhereThePlayerIsTurnedToAgain() {
    HeardSong song;
    song.hearTimeline(1000, 0, 180923, 0);
    song.hearName(true, 100);
    song.hearName(true, 100000);
    song.hearTimeline(500, 100500, 180923, 100500);
    QCOMPARE(song.durationMs(), 0);

    song.comeBack();
    QVERIFY(!song.isNamed());
    QVERIFY(!song.place().has_value());
    song.hearTimeline(20000, 120000, 180923, 120000);
    song.hearName(false, 120050);
    QCOMPARE(song.durationMs(), 0);
    QVERIFY(song.place().has_value());
    QCOMPARE(song.place()->positionMs, 20000);
}

void TestHeardSong::knowsWhereASongIsThatBeganWhileNobodyListened() {
    HeardSong song;
    song.hearTimeline(19000, 0, 56503, 0);
    song.hearName(true, 100);

    // A browser says it once: another one, that happens to be at the same place.
    song.comeBack();
    song.hearTimeline(19500, 60000, 184894, 60000);
    song.hearName(true, 60300);
    QCOMPARE(song.durationMs(), 184894);
    QVERIFY(song.place().has_value());
    QCOMPARE(song.place()->positionMs, 19500);
}

QTEST_APPLESS_MAIN(TestHeardSong)

#include "tst_heard_song.moc"
