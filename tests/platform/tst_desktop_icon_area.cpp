#include "platform/windows/desktop_icon_area.h"

#include <QGuiApplication>
#include <QMargins>
#include <QObject>
#include <QRect>
#include <QScreen>
#include <QTest>

using lw::platform::IconArea;
using lw::platform::iconColumnsFor;
using lw::platform::measureDesktopIconArea;

class TestDesktopIconArea : public QObject {
    Q_OBJECT

private slots:
    void countsNoColumnsForNoIcons();
    void countsOneColumnForLessThanAColumnful_data();
    void countsOneColumnForLessThanAColumnful();
    void startsASecondColumnForOneIconTooMany();
    void countsNothingWhenItDoesNotKnowHowTallAColumnIs_data();
    void countsNothingWhenItDoesNotKnowHowTallAColumnIs();

    void asksTheRealDesktop();
    void reportsNothingForAScreenTheIconsAreNotOn();
};

void TestDesktopIconArea::countsNoColumnsForNoIcons() {
    // A desktop someone has cleared keeps nothing clear.
    QCOMPARE(iconColumnsFor(0, 20), 0);
    QCOMPARE(iconColumnsFor(-3, 20), 0);
}

void TestDesktopIconArea::countsOneColumnForLessThanAColumnful_data() {
    QTest::addColumn<int>("icons");

    QTest::newRow("one") << 1;
    QTest::newRow("a few") << 7;
    QTest::newRow("exactly a column") << 20;
}

void TestDesktopIconArea::countsOneColumnForLessThanAColumnful() {
    QFETCH(int, icons);

    QCOMPARE(iconColumnsFor(icons, 20), 1);
}

void TestDesktopIconArea::startsASecondColumnForOneIconTooMany() {
    // A column with one icon in it is still a column the words have to stay
    // out of, so this rounds up rather than down.
    QCOMPARE(iconColumnsFor(21, 20), 2);
    QCOMPARE(iconColumnsFor(40, 20), 2);
    QCOMPARE(iconColumnsFor(41, 20), 3);
}

void TestDesktopIconArea::countsNothingWhenItDoesNotKnowHowTallAColumnIs_data() {
    QTest::addColumn<int>("rowsPerColumn");

    QTest::newRow("none") << 0;
    QTest::newRow("negative") << -4;
}

void TestDesktopIconArea::countsNothingWhenItDoesNotKnowHowTallAColumnIs() {
    QFETCH(int, rowsPerColumn);

    // Better to keep nothing clear than to divide by a number nobody knows
    // and keep a screenful clear.
    QCOMPARE(iconColumnsFor(30, rowsPerColumn), 0);
}

void TestDesktopIconArea::asksTheRealDesktop() {
    const QScreen* screen = QGuiApplication::primaryScreen();
    QVERIFY(screen != nullptr);

    // This one talks to the real shell. What it finds depends on the machine,
    // so what is checked is that the answer is usable: a measurement that
    // kept half the screen clear would be worse than none.
    const IconArea area = measureDesktopIconArea(screen->geometry());

    QVERIFY(area.columns >= 0);
    QVERIFY(area.leftPx >= 0);
    QVERIFY2(
        area.leftPx < screen->geometry().width() / 2,
        qPrintable(QStringLiteral("%1 px of %2").arg(area.leftPx).arg(screen->geometry().width())));

    if (!area.measured) {
        QCOMPARE(area.margins(), QMargins{});
    }
}

void TestDesktopIconArea::reportsNothingForAScreenTheIconsAreNotOn() {
    // A rectangle nowhere near any monitor, which is what a second screen
    // looks like from the icons' point of view.
    const IconArea area = measureDesktopIconArea(QRect(-40000, -40000, 800, 600));

    QVERIFY(!area.measured);
    QCOMPARE(area.margins(), QMargins{});
}

QTEST_MAIN(TestDesktopIconArea)

#include "tst_desktop_icon_area.moc"
