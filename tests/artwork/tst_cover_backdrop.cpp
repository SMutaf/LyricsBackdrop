#include "artwork/cover_backdrop.h"

#include <QImage>
#include <QtTest>

using lw::artwork::coverBackdrop;

// The ground made of a cover, for a picture of a card.
class TestCoverBackdrop : public QObject {
    Q_OBJECT

private slots:
    void hasTheCoversColoursWhereTheyWere();
    void leavesNoEdgeOfTheCover();
    void isNothingForNothing();
};

void TestCoverBackdrop::hasTheCoversColoursWhereTheyWere() {
    // Red over blue, and not a square.
    QImage cover(300, 200, QImage::Format_RGB32);
    cover.fill(QColor(210, 40, 40));
    for (int y = 100; y < 200; ++y) {
        for (int x = 0; x < 300; ++x) {
            cover.setPixelColor(x, y, QColor(30, 50, 210));
        }
    }

    const QImage ground = coverBackdrop(cover, 400);
    QCOMPARE(ground.size(), QSize(400, 400));

    const QColor top = ground.pixelColor(200, 10);
    const QColor foot = ground.pixelColor(200, 390);
    QVERIFY2(top.red() > top.blue(), qPrintable(top.name()));
    QVERIFY2(foot.blue() > foot.red(), qPrintable(foot.name()));

    // Darker than it, so that a card stands out from it.
    QVERIFY(top.value() < 210);
    QVERIFY(foot.value() < 210);
}

void TestCoverBackdrop::leavesNoEdgeOfTheCover() {
    // Black and white side by side, which is as sharp as an edge can be.
    QImage cover(200, 200, QImage::Format_RGB32);
    for (int y = 0; y < 200; ++y) {
        for (int x = 0; x < 200; ++x) {
            cover.setPixelColor(x, y, x < 100 ? Qt::black : Qt::white);
        }
    }

    const QImage ground = coverBackdrop(cover, 400);
    int steepest = 0;
    for (int x = 1; x < 400; ++x) {
        steepest = qMax(steepest,
                        qAbs(ground.pixelColor(x, 200).green() - ground.pixelColor(x - 1, 200).green()));
    }
    QVERIFY2(steepest <= 4, qPrintable(QString::number(steepest)));
}

void TestCoverBackdrop::isNothingForNothing() {
    QVERIFY(coverBackdrop({}, 400).isNull());
}

QTEST_MAIN(TestCoverBackdrop)

#include "tst_cover_backdrop.moc"
