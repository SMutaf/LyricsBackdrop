#include "audio/fft.h"

#include <QObject>
#include <QTest>

#include <cmath>
#include <numbers>
#include <vector>

using lw::audio::binOfFrequency;
using lw::audio::frequencyOfBin;
using lw::audio::hannWindow;
using lw::audio::isPowerOfTwo;
using lw::audio::magnitudeSpectrum;

namespace {

constexpr int kSampleRate = 48000;

[[nodiscard]] std::vector<float> sine(double frequency, int size, double amplitude = 1.0) {
    std::vector<float> block(static_cast<std::size_t>(size));

    for (int index = 0; index < size; ++index) {
        const double phase = 2.0 * std::numbers::pi * frequency * index / kSampleRate;
        block[static_cast<std::size_t>(index)] = static_cast<float>(amplitude * std::sin(phase));
    }

    return block;
}

[[nodiscard]] int loudestBin(const std::vector<float>& magnitudes) {
    int loudest = 0;
    for (std::size_t index = 1; index < magnitudes.size(); ++index) {
        if (magnitudes[index] > magnitudes[static_cast<std::size_t>(loudest)]) {
            loudest = static_cast<int>(index);
        }
    }
    return loudest;
}

}  // namespace

// The transform, on signals whose answer is known before it is run.
class TestFft : public QObject {
    Q_OBJECT

private slots:
    void knowsWhichSizesItCanTransform_data();
    void knowsWhichSizesItCanTransform();

    void findsASineWhereItIs_data();
    void findsASineWhereItIs();

    void hearsALouderSineAsLouder();
    void hearsSilenceAsNothing();
    void refusesABlockOfAnyOtherLength();

    void windowsTheEdgesAway();
    void namesTheFrequencyOfEachPlace();
};

void TestFft::knowsWhichSizesItCanTransform_data() {
    QTest::addColumn<int>("size");
    QTest::addColumn<bool>("usable");

    QTest::newRow("one") << 1 << true;
    QTest::newRow("two") << 2 << true;
    QTest::newRow("1024") << 1024 << true;
    QTest::newRow("zero") << 0 << false;
    QTest::newRow("three") << 3 << false;
    QTest::newRow("1000") << 1000 << false;
    QTest::newRow("negative") << -4 << false;
}

void TestFft::knowsWhichSizesItCanTransform() {
    QFETCH(int, size);
    QFETCH(bool, usable);

    QCOMPARE(isPowerOfTwo(size), usable);
}

void TestFft::findsASineWhereItIs_data() {
    QTest::addColumn<double>("frequency");

    // One that lands exactly on a place in the spectrum, and others that do
    // not, because music never lands exactly anywhere.
    QTest::newRow("low") << 93.75;
    QTest::newRow("bass") << 60.0;
    QTest::newRow("middle") << 1000.0;
    QTest::newRow("high") << 8000.0;
}

void TestFft::findsASineWhereItIs() {
    QFETCH(double, frequency);

    constexpr int size = 2048;
    const std::vector<float> magnitudes = magnitudeSpectrum(sine(frequency, size));

    QCOMPARE(magnitudes.size(), static_cast<std::size_t>(size / 2));

    const int expected = binOfFrequency(frequency, size, kSampleRate);
    const int found = loudestBin(magnitudes);

    // Within one place: a sine between two of them is heard by both.
    QVERIFY2(std::abs(found - expected) <= 1,
             qPrintable(QStringLiteral("expected %1, found %2").arg(expected).arg(found)));
}

void TestFft::hearsALouderSineAsLouder() {
    constexpr int size = 2048;

    const std::vector<float> quiet = magnitudeSpectrum(sine(1000.0, size, 0.2));
    const std::vector<float> loud = magnitudeSpectrum(sine(1000.0, size, 1.0));

    const int place = binOfFrequency(1000.0, size, kSampleRate);
    QVERIFY(loud[static_cast<std::size_t>(place)] > quiet[static_cast<std::size_t>(place)] * 3.0F);
}

void TestFft::hearsSilenceAsNothing() {
    const std::vector<float> magnitudes(magnitudeSpectrum(std::vector<float>(1024, 0.0F)));

    QCOMPARE(magnitudes.size(), std::size_t{512});
    for (const float magnitude : magnitudes) {
        QVERIFY(magnitude < 1e-6F);
    }
}

void TestFft::refusesABlockOfAnyOtherLength() {
    // Half a block is not half an answer: it is a different signal with
    // edges the music never had.
    QVERIFY(magnitudeSpectrum(std::vector<float>(1000, 0.5F)).empty());
    QVERIFY(magnitudeSpectrum({}).empty());
}

void TestFft::windowsTheEdgesAway() {
    const std::vector<float> window = hannWindow(64);

    QCOMPARE(window.size(), std::size_t{64});
    QVERIFY(window.front() < 1e-6F);
    QVERIFY(window.back() < 1e-6F);
    QVERIFY(window[32] > 0.99F);
}

void TestFft::namesTheFrequencyOfEachPlace() {
    QCOMPARE(frequencyOfBin(0, 2048, kSampleRate), 0.0);
    QCOMPARE(frequencyOfBin(1, 2048, kSampleRate), kSampleRate / 2048.0);

    QCOMPARE(binOfFrequency(0.0, 2048, kSampleRate), 0);
    QCOMPARE(binOfFrequency(kSampleRate / 2048.0, 2048, kSampleRate), 1);

    // Nothing past the end of the spectrum, whatever is asked for.
    QCOMPARE(binOfFrequency(1e9, 2048, kSampleRate), 1023);
}

QTEST_APPLESS_MAIN(TestFft)

#include "tst_fft.moc"
