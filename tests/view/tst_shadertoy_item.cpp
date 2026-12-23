#include "view/shadertoy_item.h"

#include <QColor>
#include <QImage>
#include <QObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using lw::view::ShadertoyItem;

// The shader item's own sizing: how big the picture it draws into is. What
// is drawn into it is checked by eye; this is the arithmetic.
class TestShadertoyItem : public QObject {
    Q_OBJECT

private slots:
    void drawsEveryPixelUntilToldOtherwise();
    void drawsAtTheScaleItIsGiven();
    void followsItsSizeAtThatScale();
    void staysWithinWhatMakesSense();
    void drawsAgainOnlyForANewSound();
    void makesBufferASmallAndThePictureSharp();
    void readsBothShadersOfATwoPassOne();
    void drawsNothingWhenBufferACannotBeRead();
    void drawsItsParticlesAsDotsWhenAsked();
    void stringsItsParticlesIntoLinesWhenAsked();
    void readsTheWallpaperOnlyWhenAsked();
    void cutsTheWallpaperToTheScreen();
    void hearsWhatIsRoundItApartFromTheClock();
};

void TestShadertoyItem::drawsEveryPixelUntilToldOtherwise() {
    ShadertoyItem item;
    item.setSize(QSizeF(1920, 1080));
    QCOMPARE(item.renderScale(), 1.0);

    // Nought is the item sizing the picture itself, which is what it did
    // before there was a scale.
    QCOMPARE(item.fixedColorBufferWidth(), 0);
    QCOMPARE(item.fixedColorBufferHeight(), 0);
}

void TestShadertoyItem::drawsAtTheScaleItIsGiven() {
    ShadertoyItem item;
    item.setSize(QSizeF(1920, 1080));

    item.setRenderScale(0.5);
    QCOMPARE(item.fixedColorBufferWidth(), 960);
    QCOMPARE(item.fixedColorBufferHeight(), 540);

    // And back to every pixel.
    item.setRenderScale(1.0);
    QCOMPARE(item.fixedColorBufferWidth(), 0);
    QCOMPARE(item.fixedColorBufferHeight(), 0);
}

void TestShadertoyItem::followsItsSizeAtThatScale() {
    ShadertoyItem item;
    item.setRenderScale(0.5);
    item.setSize(QSizeF(2560, 1440));
    QCOMPARE(item.fixedColorBufferWidth(), 1280);
    QCOMPARE(item.fixedColorBufferHeight(), 720);
}

void TestShadertoyItem::staysWithinWhatMakesSense() {
    ShadertoyItem item;
    item.setSize(QSizeF(1000, 1000));

    item.setRenderScale(4.0);
    QCOMPARE(item.renderScale(), 1.0);

    item.setRenderScale(0.0);
    QVERIFY(item.renderScale() > 0.0);
    QVERIFY(item.fixedColorBufferWidth() >= 1);
}

void TestShadertoyItem::drawsAgainOnlyForANewSound() {
    ShadertoyItem item;
    QSignalSpy moved(&item, &ShadertoyItem::movedChanged);

    const QList<float> sound(1024, 0.25F);
    item.setAudio(sound);
    QCOMPARE(moved.count(), 1);

    // The scene hands the same sound over again between the clock's
    // pictures; that is not a change.
    item.setAudio(sound);
    QCOMPARE(moved.count(), 1);
}

void TestShadertoyItem::makesBufferASmallAndThePictureSharp() {
    ShadertoyItem item;
    item.setSize(QSizeF(1920, 1080));
    item.setRenderScale(0.5);
    QCOMPARE(item.fixedColorBufferWidth(), 960);

    // With a Buffer A the scale is Buffer A's, which the renderer sizes;
    // the picture on the item is every pixel.
    item.setBufferA(QStringLiteral("builtin:stage_sim"));
    QCOMPARE(item.fixedColorBufferWidth(), 0);
    QCOMPARE(item.fixedColorBufferHeight(), 0);

    // And without it again, small.
    item.setBufferA(QString{});
    QCOMPARE(item.fixedColorBufferWidth(), 960);
}

void TestShadertoyItem::readsBothShadersOfATwoPassOne() {
    ShadertoyItem item;
    item.setShader(QStringLiteral("builtin:silk"));
    const int before = item.codeVersion();
    item.setBufferA(QStringLiteral("builtin:stage_sim"));

    QVERIFY(item.codeVersion() != before);
    QVERIFY(item.code().contains("iChannel0"));
    QVERIFY(item.bufferCode().contains("mainImage"));
    QVERIFY(item.error().isEmpty());
}

void TestShadertoyItem::drawsNothingWhenBufferACannotBeRead() {
    ShadertoyItem item;
    item.setShader(QStringLiteral("builtin:silk"));
    item.setBufferA(QStringLiteral("builtin:no_such_shader"));

    // Not the picture alone, reading a black Buffer A as if all were well:
    // nothing, and why.
    QVERIFY(item.code().isEmpty());
    QVERIFY(item.bufferCode().isEmpty());
    QVERIFY(item.error().startsWith(QStringLiteral("Buffer A:")));
}

// Dots and points are drawn by different shaders, so the renderer has to be
// told there is something to make again.
void TestShadertoyItem::drawsItsParticlesAsDotsWhenAsked() {
    ShadertoyItem item;
    QVERIFY(!item.dots());

    item.setShader(QStringLiteral("builtin:sound_sea"));
    item.setBufferA(QStringLiteral("builtin:sound_sea_sim"));
    item.setParticles(192);
    const int before = item.codeVersion();
    item.setDots(true);
    QVERIFY(item.dots());
    QVERIFY(item.codeVersion() != before);
    QVERIFY(item.error().isEmpty());

    const int after = item.codeVersion();
    item.setDots(true);
    QCOMPARE(item.codeVersion(), after);
}

// Lines are drawn by shaders of their own too.
void TestShadertoyItem::stringsItsParticlesIntoLinesWhenAsked() {
    ShadertoyItem item;
    QCOMPARE(item.strand(), 0);

    item.setShader(QStringLiteral("builtin:orb_threads"));
    item.setBufferA(QStringLiteral("builtin:orb_threads_sim"));
    item.setParticles(160);
    const int before = item.codeVersion();
    item.setStrand(320);
    QCOMPARE(item.strand(), 320);
    QVERIFY(item.codeVersion() != before);
    QVERIFY(item.error().isEmpty());

    const int after = item.codeVersion();
    item.setStrand(320);
    QCOMPARE(item.codeVersion(), after);
    item.setStrand(-4);
    QCOMPARE(item.strand(), 0);
}

// A photograph is slow to read and large to keep, so it is read for a shader
// that asks for it and for no other, and let go of when that one is gone.
void TestShadertoyItem::readsTheWallpaperOnlyWhenAsked() {
    QTemporaryDir folder;
    const QString path = folder.filePath(QStringLiteral("wall.png"));
    QImage wall(64, 36, QImage::Format_RGB32);
    wall.fill(QColor(200, 40, 40));
    QVERIFY(wall.save(path));

    ShadertoyItem item;
    item.setWallpaper(QUrl::fromLocalFile(path));
    item.setScreenSize(QSize(640, 360));
    QTest::qWait(50);
    QVERIFY(item.wallpaperImage().isNull());

    item.setReadsWallpaper(true);
    QTRY_VERIFY(!item.wallpaperImage().isNull());
    QCOMPARE(item.wallpaperImage().size(), QSize(640, 360));
    QCOMPARE(item.wallpaperImage().pixelColor(320, 180), QColor(200, 40, 40));

    const int version = item.wallpaperVersion();
    item.setReadsWallpaper(false);
    QVERIFY(item.wallpaperImage().isNull());
    QVERIFY(item.wallpaperVersion() != version);

    // No picture on the desktop: its colour, in the screen's shape.
    item.setWallpaper(QUrl());
    item.setWallpaperGround(QColor(10, 120, 60));
    item.setReadsWallpaper(true);
    QTRY_VERIFY(!item.wallpaperImage().isNull());
    QCOMPARE(item.wallpaperImage().size(), QSize(64, 36));
    QCOMPARE(item.wallpaperImage().pixelColor(5, 5), QColor(10, 120, 60));
}

// It lies on the screen as the wallpaper itself does: filling it, the middle
// in the middle and what is over at the sides cut off. And upside down, which
// is how a shader has its pictures.
void TestShadertoyItem::cutsTheWallpaperToTheScreen() {
    QTemporaryDir folder;
    const QString path = folder.filePath(QStringLiteral("wide.png"));
    QImage wall(400, 100, QImage::Format_RGB32);
    wall.fill(Qt::black);
    for (int y = 0; y < 100; ++y) {
        for (int x = 150; x < 250; ++x) {
            wall.setPixelColor(x, y, y < 50 ? Qt::red : Qt::blue);
        }
    }
    QVERIFY(wall.save(path));

    ShadertoyItem item;
    item.setReadsWallpaper(true);
    item.setWallpaper(QUrl::fromLocalFile(path));
    item.setScreenSize(QSize(100, 100));
    QTRY_VERIFY(!item.wallpaperImage().isNull());

    // The middle quarter of it is all there is on a square screen.
    const QImage laid = item.wallpaperImage();
    QCOMPARE(laid.size(), QSize(100, 100));
    QCOMPARE(laid.pixelColor(10, 90), QColor(Qt::red));
    QCOMPARE(laid.pixelColor(90, 90), QColor(Qt::red));
    QCOMPARE(laid.pixelColor(10, 10), QColor(Qt::blue));
    QCOMPARE(laid.pixelColor(90, 10), QColor(Qt::blue));

    // No larger than a full HD screen, whatever the screen is.
    item.setScreenSize(QSize(3840, 2160));
    QTRY_COMPARE(item.wallpaperImage().size(), QSize(1920, 1080));
}

// The song's time is asked for with every picture. Told by the signal the
// clock uses, it would ask for itself again, round and round.
void TestShadertoyItem::hearsWhatIsRoundItApartFromTheClock() {
    ShadertoyItem item;
    // Until told otherwise: the start of the song, no taskbar, a dark wall.
    QCOMPARE(item.surroundings(), QVector3D(0.0F, 1.0F, 0.0F));

    QSignalSpy moved(&item, &ShadertoyItem::movedChanged);
    QSignalSpy told(&item, &ShadertoyItem::surroundingsChanged);
    item.setSurroundings(QVector3D(0.4F, 0.95F, 0.8F));
    QCOMPARE(told.count(), 1);
    QCOMPARE(moved.count(), 0);
    item.setSurroundings(QVector3D(0.4F, 0.95F, 0.8F));
    QCOMPARE(told.count(), 1);
}

QTEST_MAIN(TestShadertoyItem)
#include "tst_shadertoy_item.moc"
