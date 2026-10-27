#include "platform/safe_area.h"

#include <QMargins>
#include <QObject>
#include <QRect>
#include <QTest>

using lw::platform::marginsKeptByTheShell;
using lw::platform::roomToKeep;
using lw::platform::widest;

// The room the lyrics have to stay out of.
//
// The view is drawn across the whole screen, under the icons and under
// whatever bar the shell keeps in front of it. These are the sums that say
// how much of it is unusable; where the rectangles come from is the
// platform's business and is not asked about here.
class TestSafeArea : public QObject {
    Q_OBJECT

private slots:
    void findsTheBarWhereverItIs_data();
    void findsTheBarWhereverItIs();

    void findsNothingOnAScreenWithNoBar();
    void refusesRectanglesThatMakeNoSense_data();
    void refusesRectanglesThatMakeNoSense();

    void keepsTheWiderOfEachSide();
    void doesNotAddUpTwoThingsKeepingTheSameEdge();

    void keepsBothWhileTheIconsAreAvoided();
    void givesTheIconRoomBackWhenNobodyAsksForIt();
    void keepsTheShellsRoomEvenThen();
};

void TestSafeArea::findsTheBarWhereverItIs_data() {
    QTest::addColumn<QRect>("screen");
    QTest::addColumn<QRect>("usable");
    QTest::addColumn<QMargins>("expected");

    const QRect screen(0, 0, 1920, 1080);

    QTest::newRow("bottom") << screen << QRect(0, 0, 1920, 1032) << QMargins(0, 0, 0, 48);
    QTest::newRow("top") << screen << QRect(0, 48, 1920, 1032) << QMargins(0, 48, 0, 0);
    QTest::newRow("left") << screen << QRect(72, 0, 1848, 1080) << QMargins(72, 0, 0, 0);
    QTest::newRow("right") << screen << QRect(0, 0, 1848, 1080) << QMargins(0, 0, 72, 0);

    // A second monitor starts somewhere other than the origin, which is
    // where an arithmetic slip would show up.
    QTest::newRow("second screen")
        << QRect(1920, 0, 1280, 1024) << QRect(1920, 0, 1280, 984) << QMargins(0, 0, 0, 40);
}

void TestSafeArea::findsTheBarWhereverItIs() {
    QFETCH(QRect, screen);
    QFETCH(QRect, usable);
    QFETCH(QMargins, expected);

    QCOMPARE(marginsKeptByTheShell(screen, usable), expected);
}

void TestSafeArea::findsNothingOnAScreenWithNoBar() {
    const QRect screen(0, 0, 1920, 1080);

    // A bar that hides itself gives the whole screen back, and the lyrics
    // get it back with it.
    QCOMPARE(marginsKeptByTheShell(screen, screen), QMargins());
}

void TestSafeArea::refusesRectanglesThatMakeNoSense_data() {
    QTest::addColumn<QRect>("screen");
    QTest::addColumn<QRect>("usable");

    const QRect screen(0, 0, 1920, 1080);

    QTest::newRow("no screen") << QRect{} << screen;
    QTest::newRow("no usable area") << screen << QRect{};
    QTest::newRow("usable area outside the screen") << screen << QRect(1920, 0, 1280, 1024);
    QTest::newRow("usable area larger than the screen") << screen << QRect(-10, -10, 2000, 1100);
}

void TestSafeArea::refusesRectanglesThatMakeNoSense() {
    QFETCH(QRect, screen);
    QFETCH(QRect, usable);

    // Keeping room clear on a guess would move the lyrics somewhere nobody
    // asked for, which is worse than keeping none.
    QCOMPARE(marginsKeptByTheShell(screen, usable), QMargins());
}

void TestSafeArea::keepsTheWiderOfEachSide() {
    const QMargins icons(150, 0, 0, 0);
    const QMargins taskbar(0, 0, 0, 48);

    QCOMPARE(widest(icons, taskbar), QMargins(150, 0, 0, 48));
    QCOMPARE(widest(taskbar, icons), QMargins(150, 0, 0, 48));
}

void TestSafeArea::doesNotAddUpTwoThingsKeepingTheSameEdge() {
    // The icon columns start after the taskbar on that edge, so the room
    // they need is the wider of the two and never the sum.
    const QMargins icons(220, 0, 0, 0);
    const QMargins taskbar(72, 0, 0, 0);

    QCOMPARE(widest(icons, taskbar), QMargins(220, 0, 0, 0));
}

void TestSafeArea::keepsBothWhileTheIconsAreAvoided() {
    const QMargins shell(0, 0, 0, 48);
    const QMargins icons(150, 0, 0, 0);

    QCOMPARE(roomToKeep(shell, icons, true), QMargins(150, 0, 0, 48));
}

void TestSafeArea::givesTheIconRoomBackWhenNobodyAsksForIt() {
    const QMargins shell(0, 0, 0, 48);
    const QMargins icons(150, 0, 0, 0);

    // The words are behind the icons, so somebody who wants them there is
    // not wrong, and the room the icons took is theirs again.
    QCOMPARE(roomToKeep(shell, icons, false), shell);
}

void TestSafeArea::keepsTheShellsRoomEvenThen() {
    const QMargins shell(0, 0, 0, 48);

    // Whatever the style asks for, a word under the taskbar is a word
    // nobody will ever see.
    QCOMPARE(roomToKeep(shell, QMargins(150, 0, 0, 0), false).bottom(), 48);
}

QTEST_APPLESS_MAIN(TestSafeArea)

#include "tst_safe_area.moc"
