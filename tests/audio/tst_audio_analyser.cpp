#include "audio/audio_analyser.h"
#include "core/i_rhythm_source.h"

#include <QList>
#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include <cmath>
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

QTEST_APPLESS_MAIN(TestAudioAnalyser)

#include "tst_audio_analyser.moc"
