#include "artwork/convolution.h"
#include "artwork/cover_network.h"
#include "artwork/resample.h"

#include <QtTest>

#include <atomic>
#include <cmath>

using namespace lw::artwork;

namespace {

// A picture that is the same everywhere: every colour of it follows from
// where it is.
[[nodiscard]] Colours pattern(int width, int height) {
    Colours picture{width, height, {}};
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            for (int colour = 0; colour < 3; ++colour) {
                picture.values.push_back(
                    static_cast<float>((x * 37 + y * 59 + colour * 83) % 256) / 255.0F);
            }
        }
    }
    return picture;
}

[[nodiscard]] float at(const Colours& picture, int x, int y, int colour) {
    return picture.values.at(
        static_cast<std::size_t>((y * picture.width + x) * 3 + colour));
}

[[nodiscard]] float farthestApart(const Colours& a, const Colours& b) {
    float most = a.values.size() == b.values.size() ? 0.0F : 1.0e9F;
    for (std::size_t i = 0; i < std::min(a.values.size(), b.values.size()); ++i) {
        most = std::max(most, std::abs(a.values[i] - b.values[i]));
    }
    return most;
}

const std::atomic<bool> kGoOn = false;

}  // namespace

class TestCoverNetwork : public QObject {
    Q_OBJECT

private slots:
    void answersAsItsAuthorsRunIt();
    void answersTheSameHoweverItIsRun();
    void stopsWhenToldTo();
    void refusesWhatIsNotANetwork();
    void readsAPictureAtAnotherSize();
    void blursWithoutChangingHowMuchThereIs();
};

// What PyTorch gives for the same picture and the same numbers.
void TestCoverNetwork::answersAsItsAuthorsRunIt() {
    QVERIFY(CoverNetwork::carried().isReady());
    const Colours large = CoverNetwork::carried().enlarged(pattern(13, 9), 2, kGoOn);
    QCOMPARE(large.width, 52);
    QCOMPARE(large.height, 36);

    struct Known {
        int x;
        int y;
        float colours[3];
    };
    const Known known[] = {
        {0, 0, {22.792F, 111.552F, 183.419F}},   {51, 0, {133.471F, 25.725F, 44.906F}},
        {0, 35, {174.492F, 34.454F, 69.485F}},   {51, 35, {176.459F, 242.056F, 110.093F}},
        {26, 17, {231.811F, 55.005F, 18.797F}},  {3, 18, {101.715F, 80.066F, 223.038F}},
        {40, 5, {242.434F, 51.825F, 16.916F}},   {13, 30, {54.170F, 101.850F, 220.678F}},
    };
    for (const Known& pixel : known) {
        for (int colour = 0; colour < 3; ++colour) {
            const float value = at(large, pixel.x, pixel.y, colour) * 255.0F;
            QVERIFY2(std::abs(value - pixel.colours[colour]) < 0.05F,
                     qPrintable(QStringLiteral("%1,%2 colour %3: %4 for %5")
                                    .arg(pixel.x).arg(pixel.y).arg(colour)
                                    .arg(value).arg(pixel.colours[colour])));
        }
    }
}

// The slow arithmetic and the fast, one thread and several, and a width that
// does not come out even in the six pixels the fast one takes at a time.
void TestCoverNetwork::answersTheSameHoweverItIsRun() {
    const Colours small = pattern(16, 21);
    const CoverNetwork& network = CoverNetwork::carried();
    const Colours plain = network.enlarged(small, 1, kGoOn, &convolveRowsPlain);
    QVERIFY(!plain.isEmpty());
    QVERIFY(farthestApart(plain, network.enlarged(small, 1, kGoOn)) < 1.0e-3F);
    QCOMPARE(farthestApart(network.enlarged(small, 1, kGoOn), network.enlarged(small, 5, kGoOn)),
             0.0F);
}

void TestCoverNetwork::stopsWhenToldTo() {
    const std::atomic<bool> stop = true;
    QVERIFY(CoverNetwork::carried().enlarged(pattern(40, 40), 3, stop).isEmpty());
}

void TestCoverNetwork::refusesWhatIsNotANetwork() {
    QTest::ignoreMessage(QtWarningMsg, "the network that enlarges covers is not there");
    QVERIFY(!CoverNetwork(QByteArray{}).isReady());

    QFile file(QStringLiteral(":/lw/artwork/cover_network.bin"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray whole = file.readAll();
    QVERIFY(CoverNetwork(whole).isReady());

    QTest::ignoreMessage(QtWarningMsg, "the network that enlarges covers is cut short");
    const CoverNetwork half(whole.left(whole.size() / 2));
    QVERIFY(!half.isReady());
    QVERIFY(half.enlarged(pattern(8, 8), 1, kGoOn).isEmpty());
}

void TestCoverNetwork::readsAPictureAtAnotherSize() {
    // A plain colour is that colour at any size.
    Colours plain{10, 7, std::vector<float>(210, 0.25F)};
    for (const Reading reading : {Reading::Average, Reading::Cubic}) {
        for (const int width : {3, 10, 41}) {
            const Colours other = resampled(plain, width, 19, reading);
            QCOMPARE(other.width, width);
            QCOMPARE(other.height, 19);
            for (const float value : other.values) {
                QVERIFY(std::abs(value - 0.25F) < 1.0e-5F);
            }
        }
    }

    // Half the size by averages is the mean of every four.
    const Colours picture = pattern(6, 4);
    const Colours halved = resampled(picture, 3, 2, Reading::Average);
    const float mean = (at(picture, 2, 2, 1) + at(picture, 3, 2, 1) + at(picture, 2, 3, 1) +
                        at(picture, 3, 3, 1)) / 4.0F;
    QVERIFY(std::abs(at(halved, 1, 1, 1) - mean) < 1.0e-5F);
}

void TestCoverNetwork::blursWithoutChangingHowMuchThereIs() {
    std::vector<float> dot(41 * 41, 0.0F);
    dot[20 * 41 + 20] = 1.0F;
    const std::vector<float> soft = blurred(dot, 41, 41, 3.0F);
    float whole = 0.0F;
    for (const float value : soft) {
        whole += value;
    }
    QVERIFY(std::abs(whole - 1.0F) < 1.0e-3F);
    QVERIFY(soft[20 * 41 + 20] < 0.03F);
    QVERIFY(std::abs(soft[20 * 41 + 17] - soft[23 * 41 + 20]) < 1.0e-6F);
}

QTEST_GUILESS_MAIN(TestCoverNetwork)

#include "tst_cover_network.moc"
