#include "audio/audio_analyser.h"
#include "core/i_rhythm_source.h"

#include <QList>
#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>

using lw::audio::AnalysisSettings;
using lw::audio::AudioAnalyser;
using lw::core::RhythmFrame;

namespace {

constexpr int kSampleRate = 48000;

// A sine of a given frequency, so many milliseconds of it.
[[nodiscard]] QList<float> sine(double frequency, int milliseconds, double amplitude = 0.8) {
    const int count = kSampleRate * milliseconds / 1000;

    QList<float> samples;
    samples.reserve(count);

    for (int index = 0; index < count; ++index) {
        const double phase = 2.0 * std::numbers::pi * frequency * index / kSampleRate;
        samples.append(static_cast<float>(amplitude * std::sin(phase)));
    }

    return samples;
}

[[nodiscard]] QList<float> silence(int milliseconds) {
    return QList<float>(kSampleRate * milliseconds / 1000, 0.0F);
}

// A thump every so often: a short burst of noise-like sound with gaps, which
// is what a drum looks like to anything measuring how the spectrum jumps.
[[nodiscard]] QList<float> pulseTrain(double bpm, int beats, int thumpMs = 60) {
    const double periodMs = 60000.0 / bpm;

    QList<float> samples;
    for (int beat = 0; beat < beats; ++beat) {
        // A low thump and a bright edge together, so that the jump is
        // across the whole spectrum the way a real hit is.
        QList<float> thump = sine(70.0, thumpMs, 0.9);
        const QList<float> edge = sine(3000.0, thumpMs, 0.5);
        for (int index = 0; index < thump.size(); ++index) {
            const double fade = 1.0 - static_cast<double>(index) / thump.size();
            thump[index] = static_cast<float>((thump[index] + edge[index]) * fade);
        }

        samples.append(thump);
        samples.append(silence(static_cast<int>(periodMs) - thumpMs));
    }

    return samples;
}


// A hit: a sine that starts at full strength and dies away over its length,
// which is what a drum is to anything listening for sudden rises.
[[nodiscard]] QList<float> hit(double frequency, int milliseconds, double amplitude = 0.8) {
    QList<float> samples = sine(frequency, milliseconds, amplitude);
    for (int index = 0; index < samples.size(); ++index) {
        const double left = 1.0 - static_cast<double>(index) / samples.size();
        samples[index] = static_cast<float>(samples[index] * left * left);
    }
    return samples;
}

// Several of a hit, so far apart, after a little quiet to listen against.
[[nodiscard]] QList<float> hits(double frequency, int count, int apartMs = 400) {
    QList<float> samples = silence(300);
    for (int index = 0; index < count; ++index) {
        samples.append(hit(frequency, 80));
        samples.append(silence(apartMs - 80));
    }
    return samples;
}

// Feeds a hit in small steps and says how much of it had been played by the
// time the analyser heard it, in milliseconds; -1 if it never did.
[[nodiscard]] double heardAfterMs(AudioAnalyser& analyser,
                                  double frequency,
                                  const std::function<qreal(const RhythmFrame&)>& of) {
    analyser.takeSamples(silence(500), kSampleRate);

    const QList<float> sound = hit(frequency, 200, 0.9);
    constexpr int kStep = 48;  // a millisecond at a time
    for (int at = 0; at < sound.size(); at += kStep) {
        analyser.takeSamples(sound.mid(at, kStep), kSampleRate);
        if (of(analyser.frame()) > 0.0) {
            return (at + kStep) * 1000.0 / kSampleRate;
        }
    }
    return -1.0;
}

}  // namespace

// The analysis, driven by signals whose answer is known in advance.
//
// Nothing here waits for a clock: the samples are the clock, so ten seconds
// of music goes through in about a millisecond and lands on exactly the
// numbers ten real seconds would have.
class TestAudioAnalyser : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();

    void handsShadertoyTwoRowsOf512();
    void putsAToneInTheShadertoyColumnItBelongsIn();

    void hearsABassNoteAsBass();
    void hearsACymbalAsTreble();
    void hearsAVoiceAsMiddle();
    void hearsSilenceAsNothing();

    void answersAsOftenAsItWasAsked();
    void keepsWhatDoesNotFillABlock();

    void putsASweepThroughEveryBin();
    void offersAsManyBinsAsAsked();
    void refusesSettingsItCannotWorkWith_data();
    void refusesSettingsItCannotWorkWith();

    void findsTheBeatsOfAPulseTrain();
    void findsTheTempoOfAPulseTrain_data();
    void findsTheTempoOfAPulseTrain();
    void callsNoBeatOnASteadyTone();
    void movesThroughTheBeatAsTheMusicDoes();

    void forgetsEverythingWhenAskedTo();

    void hearsAKickAsAKickAndNothingElse();
    void hearsASnareAsASnare();
    void hearsAHiHatAsAHiHat();
    void callsNoDrumOnASteadyTone();
    void hearsAHitSoonAfterItIsPlayed();
};

void TestAudioAnalyser::initTestCase() {
    qRegisterMetaType<RhythmFrame>();
}

void TestAudioAnalyser::hearsABassNoteAsBass() {
    AudioAnalyser analyser;
    analyser.takeSamples(sine(60.0, 300), kSampleRate);

    const RhythmFrame frame = analyser.frame();
    QVERIFY2(frame.bass > 0.5, qPrintable(QString::number(frame.bass)));
    QVERIFY2(frame.treble < 0.1, qPrintable(QString::number(frame.treble)));
}

void TestAudioAnalyser::hearsACymbalAsTreble() {
    AudioAnalyser analyser;
    analyser.takeSamples(sine(9000.0, 300), kSampleRate);

    const RhythmFrame frame = analyser.frame();
    QVERIFY2(frame.treble > 0.5, qPrintable(QString::number(frame.treble)));
    QVERIFY2(frame.bass < 0.1, qPrintable(QString::number(frame.bass)));
}

void TestAudioAnalyser::hearsAVoiceAsMiddle() {
    AudioAnalyser analyser;
    analyser.takeSamples(sine(900.0, 300), kSampleRate);

    const RhythmFrame frame = analyser.frame();
    QVERIFY2(frame.mid > 0.5, qPrintable(QString::number(frame.mid)));
    QVERIFY2(frame.bass < 0.1, qPrintable(QString::number(frame.bass)));
    QVERIFY2(frame.treble < 0.1, qPrintable(QString::number(frame.treble)));
}

void TestAudioAnalyser::hearsSilenceAsNothing() {
    AudioAnalyser analyser;
    analyser.takeSamples(silence(300), kSampleRate);

    const RhythmFrame frame = analyser.frame();
    QCOMPARE(frame.bass, 0.0);
    QCOMPARE(frame.mid, 0.0);
    QCOMPARE(frame.treble, 0.0);
    QCOMPARE(frame.beatStrength, 0.0);
}

void TestAudioAnalyser::handsShadertoyTwoRowsOf512() {
    AudioAnalyser analyser;
    analyser.takeSamples(silence(200), kSampleRate);

    const RhythmFrame quiet = analyser.frame();
    QCOMPARE(quiet.shadertoyFft.size(), 512);
    QCOMPARE(quiet.shadertoyWave.size(), 512);

    // Silence is nothing in the spectrum and a flat half in the waveform,
    // which is what a shader written for Shadertoy expects of it.
    for (int index = 0; index < 512; ++index) {
        QCOMPARE(quiet.shadertoyFft.at(index), 0.0F);
        QCOMPARE(quiet.shadertoyWave.at(index), 0.5F);
    }

    // A tone swings the waveform both ways about the half, as far one way
    // as the other. How far is the level after the input gain, which
    // evens out how loud the player was set.
    analyser.takeSamples(sine(440.0, 200), kSampleRate);
    const RhythmFrame playing = analyser.frame();
    const auto [lowest, highest] =
        std::minmax_element(playing.shadertoyWave.cbegin(), playing.shadertoyWave.cend());
    QVERIFY2(*lowest < 0.45F, qPrintable(QString::number(*lowest)));
    QVERIFY2(*highest > 0.55F, qPrintable(QString::number(*highest)));
    QVERIFY(std::abs((0.5F - *lowest) - (*highest - 0.5F)) < 0.05F);
}

void TestAudioAnalyser::putsAToneInTheShadertoyColumnItBelongsIn() {
    AudioAnalyser analyser;
    analyser.takeSamples(sine(3000.0, 600), kSampleRate);

    const QList<float> spectrum = analyser.frame().shadertoyFft;
    QCOMPARE(spectrum.size(), 512);

    // 512 columns from nothing to 24 kHz: 3 kHz is column 64.
    const auto loudest = std::max_element(spectrum.cbegin(), spectrum.cend());
    const auto column = static_cast<int>(std::distance(spectrum.cbegin(), loudest));
    QVERIFY2(std::abs(column - 64) <= 1, qPrintable(QString::number(column)));

    // Loud, as a browser would show a tone this loud, and far from the
    // tone nearly nothing.
    QVERIFY2(*loudest > 0.7F, qPrintable(QString::number(*loudest)));
    QVERIFY2(spectrum.at(300) < 0.3F, qPrintable(QString::number(spectrum.at(300))));
}

void TestAudioAnalyser::answersAsOftenAsItWasAsked() {
    AudioAnalyser analyser;

    AnalysisSettings settings;
    settings.blockSize = 1024;
    settings.hopSize = 512;
    analyser.setSettings(settings);

    QSignalSpy spy(&analyser, &AudioAnalyser::analysed);
    QVERIFY(spy.isValid());

    // A tenth of a second: the first block fills, and the rest follow a hop
    // at a time, which at this rate is about eight answers.
    analyser.takeSamples(sine(440.0, 100), kSampleRate);

    QVERIFY2(spy.count() >= 6, qPrintable(QString::number(spy.count())));
}

void TestAudioAnalyser::keepsWhatDoesNotFillABlock() {
    AudioAnalyser analyser;

    QSignalSpy spy(&analyser, &AudioAnalyser::analysed);
    QVERIFY(spy.isValid());

    // Ten samples at a time, which is how a device hands over sound: in
    // whatever lengths it likes, never in blocks.
    for (int sent = 0; sent < 400; ++sent) {
        analyser.takeSamples(sine(440.0, 1).mid(0, 10), kSampleRate);
    }

    QVERIFY(spy.count() > 0);
    QVERIFY(analyser.frame().mid > 0.0);
}

void TestAudioAnalyser::putsASweepThroughEveryBin() {
    AudioAnalyser analyser;

    AnalysisSettings settings;
    settings.binCount = 16;
    analyser.setSettings(settings);

    // Low, then high: the loudest band must move up the list with the tone.
    analyser.takeSamples(sine(50.0, 300), kSampleRate);
    const QList<qreal> low = analyser.frame().bins;

    analyser.reset();
    analyser.setSettings(settings);
    analyser.takeSamples(sine(12000.0, 300), kSampleRate);
    const QList<qreal> high = analyser.frame().bins;

    QCOMPARE(low.size(), 16);
    QCOMPARE(high.size(), 16);

    const auto loudest = [](const QList<qreal>& bins) {
        int found = 0;
        for (int index = 1; index < bins.size(); ++index) {
            if (bins[index] > bins[found]) {
                found = index;
            }
        }
        return found;
    };

    QVERIFY2(loudest(low) < 4, qPrintable(QString::number(loudest(low))));
    QVERIFY2(loudest(high) > 11, qPrintable(QString::number(loudest(high))));
}

void TestAudioAnalyser::offersAsManyBinsAsAsked() {
    AudioAnalyser analyser;

    AnalysisSettings settings;
    settings.binCount = 128;
    analyser.setSettings(settings);

    analyser.takeSamples(sine(440.0, 200), kSampleRate);

    QCOMPARE(analyser.frame().bins.size(), 128);
}

void TestAudioAnalyser::refusesSettingsItCannotWorkWith_data() {
    QTest::addColumn<int>("blockSize");
    QTest::addColumn<int>("hopSize");
    QTest::addColumn<int>("binCount");
    QTest::addColumn<bool>("usable");

    QTest::newRow("the usual") << 2048 << 512 << 32 << true;
    QTest::newRow("a block that is not a power of two") << 1000 << 500 << 32 << false;
    QTest::newRow("a hop longer than the block") << 1024 << 2048 << 32 << false;
    QTest::newRow("no bins") << 1024 << 512 << 0 << false;
    QTest::newRow("more bins than any screen needs") << 1024 << 512 << 300 << false;
}

void TestAudioAnalyser::refusesSettingsItCannotWorkWith() {
    QFETCH(int, blockSize);
    QFETCH(int, hopSize);
    QFETCH(int, binCount);
    QFETCH(bool, usable);

    AnalysisSettings settings;
    settings.blockSize = blockSize;
    settings.hopSize = hopSize;
    settings.binCount = binCount;

    QCOMPARE(settings.isUsable(), usable);

    AudioAnalyser analyser;
    analyser.setSettings(settings);

    // Settings it cannot work with leave it on the ones it had.
    QCOMPARE(analyser.settings().blockSize == blockSize, usable);
}

void TestAudioAnalyser::findsTheBeatsOfAPulseTrain() {
    AudioAnalyser analyser;

    QSignalSpy spy(&analyser, &AudioAnalyser::beatDetected);
    QVERIFY(spy.isValid());

    analyser.takeSamples(pulseTrain(120.0, 8), kSampleRate);

    // Eight thumps, give or take the first one, which lands before there is
    // anything to compare it against.
    QVERIFY2(spy.count() >= 6 && spy.count() <= 9, qPrintable(QString::number(spy.count())));
}

void TestAudioAnalyser::findsTheTempoOfAPulseTrain_data() {
    QTest::addColumn<double>("bpm");

    QTest::newRow("90") << 90.0;
    QTest::newRow("120") << 120.0;
    QTest::newRow("140") << 140.0;
}

void TestAudioAnalyser::findsTheTempoOfAPulseTrain() {
    QFETCH(double, bpm);

    AudioAnalyser analyser;
    analyser.takeSamples(pulseTrain(bpm, 12), kSampleRate);

    const qreal found = analyser.frame().tempoBpm;

    // Within a couple of beats a minute, which is closer than anybody can
    // tap along.
    QVERIFY2(std::abs(found - bpm) < 3.0,
             qPrintable(QStringLiteral("expected %1, found %2").arg(bpm).arg(found)));
}

void TestAudioAnalyser::callsNoBeatOnASteadyTone() {
    AudioAnalyser analyser;

    QSignalSpy spy(&analyser, &AudioAnalyser::beatDetected);
    QVERIFY(spy.isValid());

    // A note held for two seconds has no beat in it, however loud it is.
    analyser.takeSamples(sine(220.0, 2000), kSampleRate);

    QCOMPARE(spy.count(), 0);
}

void TestAudioAnalyser::movesThroughTheBeatAsTheMusicDoes() {
    AudioAnalyser analyser;
    analyser.takeSamples(pulseTrain(120.0, 12), kSampleRate);

    const RhythmFrame frame = analyser.frame();

    QVERIFY(frame.tempoBpm > 0.0);
    QVERIFY(frame.tempoPhase >= 0.0);
    QVERIFY(frame.tempoPhase <= 1.0);
}

void TestAudioAnalyser::forgetsEverythingWhenAskedTo() {
    AudioAnalyser analyser;
    analyser.takeSamples(pulseTrain(120.0, 8), kSampleRate);
    QVERIFY(analyser.frame().tempoBpm > 0.0);

    analyser.reset();

    const RhythmFrame frame = analyser.frame();
    QCOMPARE(frame.tempoBpm, 0.0);
    QCOMPARE(frame.bass, 0.0);
    QVERIFY(frame.bins.isEmpty());
}

void TestAudioAnalyser::hearsAKickAsAKickAndNothingElse() {
    AudioAnalyser analyser;

    qreal kick = 0.0;
    qreal hat = 0.0;
    const QList<float> sound = hits(60.0, 4);
    for (int at = 0; at < sound.size(); at += 256) {
        analyser.takeSamples(sound.mid(at, 256), kSampleRate);
        kick = std::max(kick, analyser.frame().kick);
        hat = std::max(hat, analyser.frame().hat);
    }

    QVERIFY2(kick >= 0.45, qPrintable(QString::number(kick)));
    QCOMPARE(hat, 0.0);
}

void TestAudioAnalyser::hearsASnareAsASnare() {
    AudioAnalyser analyser;

    qreal snare = 0.0;
    qreal kick = 0.0;
    const QList<float> sound = hits(3000.0, 4);
    for (int at = 0; at < sound.size(); at += 256) {
        analyser.takeSamples(sound.mid(at, 256), kSampleRate);
        snare = std::max(snare, analyser.frame().snare);
        kick = std::max(kick, analyser.frame().kick);
    }

    QVERIFY2(snare >= 0.45, qPrintable(QString::number(snare)));
    QCOMPARE(kick, 0.0);
}

void TestAudioAnalyser::hearsAHiHatAsAHiHat() {
    AudioAnalyser analyser;

    qreal hat = 0.0;
    qreal kick = 0.0;
    const QList<float> sound = hits(10000.0, 4, 250);
    for (int at = 0; at < sound.size(); at += 256) {
        analyser.takeSamples(sound.mid(at, 256), kSampleRate);
        hat = std::max(hat, analyser.frame().hat);
        kick = std::max(kick, analyser.frame().kick);
    }

    QVERIFY2(hat >= 0.45, qPrintable(QString::number(hat)));
    QCOMPARE(kick, 0.0);
}

void TestAudioAnalyser::callsNoDrumOnASteadyTone() {
    AudioAnalyser analyser;

    // Past the moment it starts, a held note is no drum.
    analyser.takeSamples(sine(100.0, 500), kSampleRate);
    qreal most = 0.0;
    const QList<float> held = sine(100.0, 2000);
    for (int at = 0; at < held.size(); at += 256) {
        analyser.takeSamples(held.mid(at, 256), kSampleRate);
        const RhythmFrame frame = analyser.frame();
        most = std::max({most, frame.kick, frame.snare, frame.hat});
    }

    // What was left of the start has long fallen away and nothing new came.
    QCOMPARE(most, 0.0);
}

void TestAudioAnalyser::hearsAHitSoonAfterItIsPlayed() {
    // How much of a kick has been played before the analysis says so. This
    // is the part of the picture's lateness that is ours alone, before the
    // sound card's and the screen's; the whole of it should stay under the
    // forty-five milliseconds after which people see a picture lag.
    AudioAnalyser now;
    const double kick = heardAfterMs(now, 60.0, [](const RhythmFrame& f) { return f.kick; });

    AudioAnalyser hat;
    const double hatAfter = heardAfterMs(hat, 10000.0, [](const RhythmFrame& f) { return f.hat; });

    // And the same kick with the step this used to have, for comparison.
    AudioAnalyser before;
    AnalysisSettings settings;
    settings.hopSize = 512;
    before.setSettings(settings);
    const double kickBefore =
        heardAfterMs(before, 60.0, [](const RhythmFrame& f) { return f.kick; });

    qInfo().noquote() << QStringLiteral("kick heard after %1 ms (at the old step: %2 ms), "
                                        "hi-hat after %3 ms")
                             .arg(kick)
                             .arg(kickBefore)
                             .arg(hatAfter);

    QVERIFY(kick > 0.0);
    QVERIFY(hatAfter > 0.0);
    QVERIFY2(kick <= 20.0, qPrintable(QString::number(kick)));
    QVERIFY2(hatAfter <= 20.0, qPrintable(QString::number(hatAfter)));
}

QTEST_APPLESS_MAIN(TestAudioAnalyser)

#include "tst_audio_analyser.moc"
