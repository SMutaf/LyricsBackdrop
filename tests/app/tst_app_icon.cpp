#include "app/app_icon.h"

#include <QColor>
#include <QFile>
#include <QIcon>
#include <QImage>
#include <QImageReader>
#include <QList>
#include <QObject>
#include <QRect>
#include <QTest>

using lw::app::appIcon;
using lw::app::appIconLines;
using lw::app::appIconSizes;
using lw::app::drawnAppIcon;

// The application's mark, at every size it is asked for: as much room at the
// left as at the right, and the same gap between its lines, which at sixteen
// pixels is one pixel's difference to get wrong.
class TestAppIcon : public QObject {
    Q_OBJECT

private slots:
    void sitsInTheMiddleWithEqualGaps_data();
    void sitsInTheMiddleWithEqualGaps();
    void keepsTheEdgesOfItsLinesSharp();
    void standsOnALightPlate();
    void offersEverySizeItIsAskedFor();
};

void TestAppIcon::sitsInTheMiddleWithEqualGaps_data() {
    QTest::addColumn<int>("size");
    for (const int size : appIconSizes() + QList<int>{1000, 1024}) {
        QTest::newRow(qPrintable(QString::number(size))) << size;
    }
}

void TestAppIcon::sitsInTheMiddleWithEqualGaps() {
    QFETCH(int, size);

    const QList<QRect> lines = appIconLines(size);
    QCOMPARE(lines.size(), 3);
    const QRect& first = lines.at(0);
    const QRect& middle = lines.at(1);
    const QRect& last = lines.at(2);

    // Lines of a song: one height, three lengths, the middle one the longest.
    QCOMPARE(middle.height(), first.height());
    QCOMPARE(last.height(), first.height());
    QVERIFY(first.height() >= 2);
    QVERIFY(first.width() < last.width());
    QVERIFY(last.width() < middle.width());

    // As much room on the left as on the right, and above as below.
    QVERIFY(first.left() > 0);
    QCOMPARE(first.left(), size - (middle.left() + middle.width()));
    QVERIFY(last.left() + last.width() <= middle.left() + middle.width());
    QCOMPARE(first.top(), size - (last.top() + last.height()));

    // The same gap twice, and the same step to the right twice.
    QCOMPARE(middle.top() - first.top(), last.top() - middle.top());
    QVERIFY(middle.top() - first.top() > first.height());
    QCOMPARE(middle.left() - first.left(), last.left() - middle.left());
    QVERIFY(middle.left() > first.left());
}

void TestAppIcon::keepsTheEdgesOfItsLinesSharp() {
    // Down through the middle of each line there is the ground and the line,
    // and nothing in between where an edge fell inside a pixel.
    const QRgb ground = qRgb(0xf5, 0xf5, 0xf5);
    const QList<QRgb> inks = {qRgb(0xb5, 0xb5, 0xb5), qRgb(0x81, 0x81, 0x81), qRgb(0, 0, 0)};
    for (const int size : appIconSizes()) {
        const QImage image = drawnAppIcon(size);
        const QList<QRect> lines = appIconLines(size);
        for (qsizetype each = 0; each < lines.size(); ++each) {
            const QRect& line = lines.at(each);
            const int across = line.center().x();
            QCOMPARE(image.pixel(across, line.top() - 1), ground);
            QCOMPARE(image.pixel(across, line.top()), inks.at(each));
            QCOMPARE(image.pixel(across, line.bottom()), inks.at(each));
            QCOMPARE(image.pixel(across, line.bottom() + 1), ground);
        }
    }
}

void TestAppIcon::standsOnALightPlate() {
    const QImage plate = drawnAppIcon(64);
    QCOMPARE(plate.pixelColor(0, 0).alpha(), 0);
    QCOMPARE(plate.pixelColor(32, 1), QColor(0xf5, 0xf5, 0xf5));
}

void TestAppIcon::offersEverySizeItIsAskedFor() {
    const QIcon icon = appIcon();
    for (const int size : appIconSizes()) {
        QVERIFY2(icon.availableSizes().contains(QSize(size, size)), qPrintable(QString::number(size)));
    }

    // The file the program carries is the same drawing, written by a tool:
    // it has to be written again when the drawing changes.
    QImageReader file(QStringLiteral(LW_ICON_FILE));
    QCOMPARE(file.imageCount(), static_cast<int>(appIconSizes().size()));
    for (int each = 0; each < file.imageCount(); ++each) {
        QVERIFY(file.jumpToImage(each));
        const QImage kept = file.read().convertToFormat(QImage::Format_ARGB32);
        QCOMPARE(kept, drawnAppIcon(kept.width()).convertToFormat(QImage::Format_ARGB32));
    }
}

QTEST_MAIN(TestAppIcon)
#include "tst_app_icon.moc"
