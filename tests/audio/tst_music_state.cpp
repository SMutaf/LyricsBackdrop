#include "audio/music_state_analyser.h"

#include <QObject>
#include <QString>
#include <QTest>

#include <cmath>
#include <numbers>

using lw::audio::MusicStateAnalyser;
using lw::audio::MusicStateSettings;

namespace {

// How often the analysis answers. The real one is about ninety times a
// second; this is near enough and makes the arithmetic in a test readable.
constexpr int kStepMs = 16;

// A passage, played through the analyser. The three bands and how much the
// spectrum is jumping are what the real analyser hands over, so that is
// what a test hands over too.
struct Passage {
    double bass = 0.0;
    double mid = 0.0;
    double treble = 0.0;
    double jump = 0.0;
};

[[nodiscard]] Passage silence() {
    return {};
}

// Something held: there is energy, and the spectrum is barely moving.
[[nodiscard]] Passage sustained(double level) {
    return {level * 0.8, level, level * 0.5, level * 0.004};
}

// Something struck: the same energy, arriving in hits.
[[nodiscard]] Passage percussive(double level) {
    return {level, level * 0.8, level * 0.7, level * 0.5};
}

void play(MusicStateAnalyser& music, const Passage& passage, int forMs) {
    for (int elapsed = 0; elapsed < forMs; elapsed += kStepMs) {
        music.take(passage.bass, passage.mid, passage.treble, passage.jump, kStepMs);
    }
}

// A swell: the same sound getting louder over the whole stretch.
void swell(MusicStateAnalyser& music, double from, double to, int forMs) {
    for (int elapsed = 0; elapsed < forMs; elapsed += kStepMs) {
        const double along = static_cast<double>(elapsed) / forMs;
        const Passage passage = sustained(from + (to - from) * along);
        music.take(passage.bass, passage.mid, passage.treble, passage.jump, kStepMs);
    }
}

// Plays until a drop is called, or gives up. Returns how long it took.
[[nodiscard]] int playUntilDrop(MusicStateAnalyser& music, const Passage& passage, int giveUpMs) {
    for (int elapsed = 0; elapsed < giveUpMs; elapsed += kStepMs) {
        music.take(passage.bass, passage.mid, passage.treble, passage.jump, kStepMs);
        if (music.justDropped()) {
            return elapsed;
        }
    }

    return -1;
}

[[nodiscard]] int dropsIn(MusicStateAnalyser& music, const Passage& passage, int forMs) {
    int called = 0;
    for (int elapsed = 0; elapsed < forMs; elapsed += kStepMs) {
        music.take(passage.bass, passage.mid, passage.treble, passage.jump, kStepMs);
        if (music.justDropped()) {
            ++called;
        }
    }

    return called;
}

}  // namespace

class TestMusicState : public QObject {
    Q_OBJECT

private slots:
    void refusesSettingsThatMakeNoSense();

    void hearsNothingAsSilence();
    void hearsAnythingAtAllAsNotSilence();

    void putsAQuietSongAtTheTopOfItsOwnRange();
    void callsHeldSoundSustainedAndHitsPercussive();

    void findsASwellAndNotASingleLoudBar();

    void callsADropWhenTheFloorFallsIn();
    void callsTheDropOnceAndNotAgainUntilItCalmsDown();
    void callsNoDropInASteadyRhythmicPassage();
    void holdsTheDropLongEnoughToBeRead();
    void findsMoreWithTheSensitivityTurnedUp();
};

void TestMusicState::refusesSettingsThatMakeNoSense() {
    MusicStateAnalyser music;
    const MusicStateSettings good = music.settings();

    MusicStateSettings bad;
    bad.longWindowMs = 100;  // shorter than the short one
    music.configure(bad);

    QCOMPARE(music.settings().longWindowMs, good.longWindowMs);

    bad = {};
    bad.dropSensitivity = 0.0;
    music.configure(bad);

    QCOMPARE(music.settings().dropSensitivity, good.dropSensitivity);
}

void TestMusicState::hearsNothingAsSilence() {
    MusicStateAnalyser music;

    play(music, silence(), 1000);

    QVERIFY(music.state().silent);
    QCOMPARE(music.state().intensity, 0.0);
}

void TestMusicState::hearsAnythingAtAllAsNotSilence() {
    MusicStateAnalyser music;

    play(music, silence(), 1000);
    play(music, sustained(0.4), 500);

    QVERIFY(!music.state().silent);
}

void TestMusicState::putsAQuietSongAtTheTopOfItsOwnRange() {
    // The whole point of the thing. A record mastered quietly has to be
    // able to reach the top of its own range, or it never does anything;
    // a loud one has to be able to reach the bottom of its own, or it is
    // pinned at full from the first bar to the last.
    MusicStateAnalyser quietSong;
    MusicStateAnalyser loudSong;

    for (auto* music : {&quietSong, &loudSong}) {
        music->reset();
    }

    const double quiet = 0.10;
    const double loud = 0.85;

    play(quietSong, sustained(quiet * 0.3), 6000);
    play(quietSong, sustained(quiet), 4000);

    play(loudSong, sustained(loud * 0.3), 6000);
    play(loudSong, sustained(loud), 4000);

    QVERIFY2(quietSong.state().intensity > 0.8,
             qPrintable(QString::number(quietSong.state().intensity)));
    QVERIFY2(loudSong.state().intensity > 0.8,
             qPrintable(QString::number(loudSong.state().intensity)));
}

void TestMusicState::callsHeldSoundSustainedAndHitsPercussive() {
    MusicStateAnalyser music;

    // Both at once, so that the range it has taken covers the two, which
    // is what it would have on any real record.
    play(music, sustained(0.5), 4000);
    play(music, percussive(0.5), 4000);
    const qreal struck = music.state().character;

    play(music, sustained(0.5), 4000);
    const qreal held = music.state().character;

    QVERIFY2(struck > 0.7, qPrintable(QString::number(struck)));
    QVERIFY2(held < 0.3, qPrintable(QString::number(held)));
}

void TestMusicState::findsASwellAndNotASingleLoudBar() {
    MusicStateAnalyser music;

    play(music, sustained(0.25), 8000);
    QVERIFY2(music.state().buildUp < 0.2, qPrintable(QString::number(music.state().buildUp)));

    swell(music, 0.25, 0.85, 6000);
    QVERIFY2(music.state().buildUp > 0.6, qPrintable(QString::number(music.state().buildUp)));

    // One loud bar in a steady passage is not a swell. The energy has to
    // have been climbing for long enough that the slow average has not
    // caught up with it.
    MusicStateAnalyser steady;
    play(steady, sustained(0.4), 8000);
    play(steady, sustained(0.75), 400);

    QVERIFY2(steady.state().buildUp < 0.5, qPrintable(QString::number(steady.state().buildUp)));
}

void TestMusicState::callsADropWhenTheFloorFallsIn() {
    MusicStateAnalyser music;

    // A quiet held passage, a swell, and then the thing arriving.
    play(music, sustained(0.2), 8000);
    swell(music, 0.2, 0.5, 4000);

    const int took = playUntilDrop(music, percussive(0.95), 2000);

    QVERIFY2(took >= 0, "no drop was called at all");
    QVERIFY2(took < 500, qPrintable(QString::number(took) + QStringLiteral(" ms")));
    QVERIFY2(music.state().drop > 0.4, qPrintable(QString::number(music.state().drop)));
}

void TestMusicState::callsTheDropOnceAndNotAgainUntilItCalmsDown() {
    MusicStateAnalyser music;

    play(music, sustained(0.2), 8000);
    swell(music, 0.2, 0.5, 4000);

    QVERIFY(playUntilDrop(music, percussive(0.95), 2000) >= 0);

    // It carries on at the same level. A chorus is not a drop on every
    // bar of itself.
    QCOMPARE(dropsIn(music, percussive(0.95), 8000), 0);

    // Calm down, swell again, and it is allowed to land again.
    play(music, sustained(0.15), 6000);
    swell(music, 0.15, 0.45, 4000);

    QVERIFY(playUntilDrop(music, percussive(0.95), 2000) >= 0);
}

void TestMusicState::callsNoDropInASteadyRhythmicPassage() {
    MusicStateAnalyser music;

    // Four minutes of a steady beat at one level. Nothing here is a drop,
    // and calling one would be worse than never calling any.
    play(music, percussive(0.6), 4000);

    QCOMPARE(dropsIn(music, percussive(0.6), 240000), 0);
}

void TestMusicState::holdsTheDropLongEnoughToBeRead() {
    MusicStateAnalyser music;

    play(music, sustained(0.2), 8000);
    swell(music, 0.2, 0.5, 4000);
    QVERIFY(playUntilDrop(music, percussive(0.95), 2000) >= 0);

    // Whoever reads this does it at their own rate, which is not this one.
    // Half the hold later it is still there to be read.
    play(music, percussive(0.95), MusicStateAnalyser::kDropHoldMs / 2);
    QVERIFY2(music.state().drop > 0.0, "the drop was gone before anybody could read it");

    // And then it is a moment that has passed.
    play(music, percussive(0.95), MusicStateAnalyser::kDropHoldMs);
    QCOMPARE(music.state().drop, 0.0);
}

void TestMusicState::findsMoreWithTheSensitivityTurnedUp() {
    // The quietest arrival that is still called a drop, for a given
    // sensitivity. Asked this way round rather than by picking one arrival
    // and a pair of numbers, because what the setting is for is finding
    // gentler things, and that is a threshold rather than a yes or a no.
    const auto quietestCaught = [](double sensitivity) {
        for (int tenth = 45; tenth <= 95; ++tenth) {
            MusicStateAnalyser music;

            MusicStateSettings settings;
            settings.dropSensitivity = sensitivity;
            music.configure(settings);

            // Struck all the way through, so that what the sensitivity is
            // being asked about is how much louder the arrival has to be
            // and nothing else. A lead-in that is held and an arrival that
            // is struck is a change of texture, and that is decided before
            // the sensitivity ever gets a say.
            play(music, percussive(0.30), 8000);
            for (int step = 0; step < 4000; step += kStepMs) {
                const Passage along = percussive(0.30 + 0.12 * step / 4000.0);
                music.take(along.bass, along.mid, along.treble, along.jump, kStepMs);
            }

            if (playUntilDrop(music, percussive(tenth / 100.0), 2000) >= 0) {
                return tenth / 100.0;
            }
        }

        return 1.0;
    };

    const double eager = quietestCaught(3.0);
    const double grudging = quietestCaught(0.4);

    QVERIFY2(
        eager < grudging,
        qPrintable(QString::number(eager) + QStringLiteral(" vs ") + QString::number(grudging)));
}

QTEST_MAIN(TestMusicState)
#include "tst_music_state.moc"
