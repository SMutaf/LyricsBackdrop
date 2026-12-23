#include "artwork/cover_enlarger.h"
#include "artwork/enlarged_cover.h"

#include <QBuffer>
#include <QImage>
#include <QSignalSpy>
#include <QtTest>

#include <atomic>
#include <cmath>

using namespace lw::artwork;

namespace {

// A cover of a few plain shapes, of its own for every number.
[[nodiscard]] QImage drawn(int width, int height, int number = 0) {
    QImage picture(width, height, QImage::Format_RGB32);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const bool inside = std::hypot(x - width / 2.0, y - height / 2.0) < width / 3.0;
            picture.setPixelColor(x, y, inside ? QColor(230, 90 + number * 20, 60)
                                               : QColor(20, 40 + 100 * y / height, 120));
        }
    }
    return picture;
}

[[nodiscard]] QByteArray written(const QImage& picture) {
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    picture.save(&buffer, "PNG");
    return bytes;
}

const std::atomic<bool> kGoOn = false;

}  // namespace

class TestCoverEnlarger : public QObject {
    Q_OBJECT

private slots:
    void knowsWhichCoversGain();
    void makesThemFourTimesAsLarge();
    void keepsTheirColours();
    void keepsWhatALargerOneHas();
    void saysWhenOneIsReadyAndKeepsIt();
    void leavesWhatIsLargeOrNoPicture();
    void forgetsTheOneBefore();
    void canBeTakenAwayWhileItWorks();
};

void TestCoverEnlarger::knowsWhichCoversGain() {
    QVERIFY(isWorthEnlarging({300, 300}));
    QVERIFY(isWorthEnlarging({640, 640}));
    QVERIFY(isWorthEnlarging({320, 180}));
    QVERIFY(!isWorthEnlarging({1000, 1000}));
    QVERIFY(!isWorthEnlarging({48, 48}));
    QVERIFY(!isWorthEnlarging({}));
}

void TestCoverEnlarger::makesThemFourTimesAsLarge() {
    QCOMPARE(enlargedCover(drawn(120, 90), 2, kGoOn).size(), QSize(480, 360));
    QVERIFY(enlargedCover(QImage{}, 2, kGoOn).isNull());

    const std::atomic<bool> stop = true;
    QVERIFY(enlargedCover(drawn(120, 90), 2, stop).isNull());
}

// Made small again it is the cover it was made from.
void TestCoverEnlarger::keepsTheirColours() {
    const QImage cover = drawn(120, 120);
    const QImage again = enlargedCover(cover, 2, kGoOn)
                             .scaled(cover.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    double apart = 0.0;
    for (int y = 0; y < cover.height(); ++y) {
        for (int x = 0; x < cover.width(); ++x) {
            const QColor a = cover.pixelColor(x, y);
            const QColor b = again.pixelColor(x, y);
            apart += std::abs(a.red() - b.red()) + std::abs(a.green() - b.green()) +
                     std::abs(a.blue() - b.blue());
        }
    }
    apart /= 3.0 * cover.width() * cover.height();
    QVERIFY2(apart < 2.0, qPrintable(QString::number(apart)));
}

// One larger than the network is given comes out no worse than it went in:
// lines two pixels wide are still there.
void TestCoverEnlarger::keepsWhatALargerOneHas() {
    QImage cover(600, 120, QImage::Format_RGB32);
    for (int y = 0; y < cover.height(); ++y) {
        for (int x = 0; x < cover.width(); ++x) {
            cover.setPixelColor(x, y, x / 2 % 2 == 0 ? QColor(200, 200, 200) : QColor(50, 50, 50));
        }
    }
    const QImage large = enlargedCover(cover, 2, kGoOn);
    QCOMPARE(large.size(), QSize(1600, 320));
    int least = 255;
    int most = 0;
    for (int x = 700; x < 740; ++x) {
        least = std::min(least, large.pixelColor(x, 160).red());
        most = std::max(most, large.pixelColor(x, 160).red());
    }
    QVERIFY2(most - least > 90, qPrintable(QStringLiteral("%1 to %2").arg(least).arg(most)));
}

void TestCoverEnlarger::saysWhenOneIsReadyAndKeepsIt() {
    CoverEnlarger enlarger;
    QSignalSpy ready(&enlarger, &CoverEnlarger::ready);
    const QByteArray cover = written(drawn(100, 100));
    QVERIFY(enlarger.made(cover).isEmpty());

    // Named over and over, as a player does, it is made once.
    enlarger.enlarge(cover);
    enlarger.enlarge(cover);
    QTRY_COMPARE_WITH_TIMEOUT(ready.count(), 1, 20000);
    QCOMPARE(ready.at(0).at(0).toByteArray(), cover);
    const QByteArray large = ready.at(0).at(1).toByteArray();
    QCOMPARE(QImage::fromData(large).size(), QSize(400, 400));
    QCOMPARE(enlarger.made(cover), large);
    enlarger.enlarge(cover);
    QTest::qWait(50);
    QCOMPARE(ready.count(), 1);

    // Gone back to later, it is there at once.
    enlarger.stop();
    enlarger.enlarge(cover);
    QCOMPARE(ready.count(), 2);
    QCOMPARE(ready.at(1).at(1).toByteArray(), large);
}

void TestCoverEnlarger::leavesWhatIsLargeOrNoPicture() {
    CoverEnlarger enlarger;
    QSignalSpy ready(&enlarger, &CoverEnlarger::ready);
    enlarger.enlarge(written(drawn(1000, 1000)));
    QTest::qWait(300);
    enlarger.enlarge(QByteArrayLiteral("not a picture"));
    QTest::qWait(100);
    enlarger.enlarge({});
    QTest::qWait(50);
    QCOMPARE(ready.count(), 0);
}

void TestCoverEnlarger::forgetsTheOneBefore() {
    CoverEnlarger enlarger;
    QSignalSpy ready(&enlarger, &CoverEnlarger::ready);
    const QByteArray second = written(drawn(100, 100, 2));
    enlarger.enlarge(written(drawn(300, 300, 1)));
    QTest::qWait(20);
    enlarger.enlarge(second);
    QTRY_COMPARE_WITH_TIMEOUT(ready.count(), 1, 20000);
    QCOMPARE(ready.at(0).at(0).toByteArray(), second);
    QTest::qWait(200);
    QCOMPARE(ready.count(), 1);
}

void TestCoverEnlarger::canBeTakenAwayWhileItWorks() {
    QElapsedTimer took;
    {
        CoverEnlarger enlarger;
        enlarger.enlarge(written(drawn(400, 400)));
        QTest::qWait(60);
        took.start();
    }
    QVERIFY2(took.elapsed() < 3000, qPrintable(QString::number(took.elapsed())));
}

QTEST_GUILESS_MAIN(TestCoverEnlarger)

#include "tst_cover_enlarger.moc"
