#include "style/album_accent.h"

#include <QBuffer>
#include <QByteArray>
#include <QColor>
#include <QImage>
#include <QObject>
#include <QPainter>
#include <QTest>

using lw::style::accentFromArtwork;
using lw::style::kMinimumLightness;

namespace {

// A square of one colour, which is the simplest cover there is.
[[nodiscard]] QImage solid(const QColor& colour, int edge = 80) {
    QImage image(edge, edge, QImage::Format_RGB32);
    image.fill(colour);
    return image;
}

// A cover that is mostly one colour with a stripe of another, which is what
// most of them are.
[[nodiscard]] QImage mostly(const QColor& background, const QColor& stripe, int stripeWidth) {
    QImage image = solid(background);

    QPainter painter(&image);
    painter.fillRect(0, 0, stripeWidth, image.height(), stripe);
    painter.end();

    return image;
}

[[nodiscard]] QByteArray asPng(const QImage& image) {
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return bytes;
}

[[nodiscard]] int hueOf(const QColor& colour) {
    return colour.hslHue();
}

}  // namespace

class TestAlbumAccent : public QObject {
    Q_OBJECT

private slots:
    void takesTheColourOfAPlainCover();
    void takesTheColourThereIsMostOf();
    void ignoresASmallSplashOfSomethingElse();
    void liftsAColourTooDarkToReadAsWords();
    void keepsAColourThatIsAlreadyBrightEnough();

    void findsNothingInAGreyCover_data();
    void findsNothingInAGreyCover();
    void findsNothingInAnEmptyImage();

    void readsACoverFromItsBytes();
    void findsNothingInBytesThatAreNotAPicture_data();
    void findsNothingInBytesThatAreNotAPicture();
    void readsALargeCoverSmall();
};

void TestAlbumAccent::takesTheColourOfAPlainCover() {
    const QColor accent = accentFromArtwork(solid(QColor(0xd0, 0x30, 0x30)));

    QVERIFY(accent.isValid());

    // The same red, near enough. The hue is what carries over; the lightness
    // is the part this is allowed to change.
    QVERIFY2(qAbs(hueOf(accent) - 0) < 20 || qAbs(hueOf(accent) - 360) < 20,
             qPrintable(QString::number(hueOf(accent))));
}

void TestAlbumAccent::takesTheColourThereIsMostOf() {
    // Mostly green with a third of it blue.
    const QColor accent =
        accentFromArtwork(mostly(QColor(0x30, 0xc0, 0x50), QColor(0x30, 0x50, 0xc0), 26));

    QVERIFY(accent.isValid());
    QVERIFY2(qAbs(hueOf(accent) - 135) < 30, qPrintable(QString::number(hueOf(accent))));
}

void TestAlbumAccent::ignoresASmallSplashOfSomethingElse() {
    // A cover is rarely one colour. A few pixels of something bright must
    // not win over the colour the whole thing is.
    const QColor accent =
        accentFromArtwork(mostly(QColor(0x30, 0x60, 0xc0), QColor(0xff, 0xd0, 0x00), 3));

    QVERIFY(accent.isValid());
    QVERIFY2(qAbs(hueOf(accent) - 220) < 30, qPrintable(QString::number(hueOf(accent))));
}

void TestAlbumAccent::liftsAColourTooDarkToReadAsWords() {
    const QColor accent = accentFromArtwork(solid(QColor(0x1a, 0x00, 0x30)));

    // Lyrics have to be read against a wallpaper. A cover of near-black
    // purple has a hue worth borrowing and a lightness that is no use.
    QVERIFY(accent.isValid());
    QCOMPARE(accent.lightness(), kMinimumLightness);
}

void TestAlbumAccent::keepsAColourThatIsAlreadyBrightEnough() {
    const QColor accent = accentFromArtwork(solid(QColor(0xff, 0xc0, 0x40)));

    QVERIFY(accent.isValid());
    QVERIFY2(accent.lightness() > kMinimumLightness,
             qPrintable(QString::number(accent.lightness())));
}

void TestAlbumAccent::findsNothingInAGreyCover_data() {
    QTest::addColumn<QColor>("colour");

    QTest::newRow("black") << QColor(0x00, 0x00, 0x00);
    QTest::newRow("white") << QColor(0xff, 0xff, 0xff);
    QTest::newRow("mid grey") << QColor(0x80, 0x80, 0x80);
    QTest::newRow("almost grey") << QColor(0x84, 0x80, 0x7c);
}

void TestAlbumAccent::findsNothingInAGreyCover() {
    QFETCH(QColor, colour);

    // Saying there is nothing is better than offering a grey nobody would
    // have chosen for their lyrics.
    QVERIFY(!accentFromArtwork(solid(colour)).isValid());
}

void TestAlbumAccent::findsNothingInAnEmptyImage() {
    QVERIFY(!accentFromArtwork(QImage{}).isValid());
}

void TestAlbumAccent::readsACoverFromItsBytes() {
    const QColor accent = accentFromArtwork(asPng(solid(QColor(0xd0, 0x30, 0x30))));

    // The platform hands over whatever format it has, which is a file rather
    // than an image.
    QVERIFY(accent.isValid());
}

void TestAlbumAccent::findsNothingInBytesThatAreNotAPicture_data() {
    QTest::addColumn<QByteArray>("bytes");

    QTest::newRow("nothing at all") << QByteArray{};
    QTest::newRow("words") << QByteArrayLiteral("this is not a picture");
    QTest::newRow("a truncated file") << asPng(solid(QColor(0xd0, 0x30, 0x30))).left(40);
}

void TestAlbumAccent::findsNothingInBytesThatAreNotAPicture() {
    QFETCH(QByteArray, bytes);

    // A player that reports something unreadable has reported no art, which
    // is not a failure worth telling anybody about.
    QVERIFY(!accentFromArtwork(bytes).isValid());
}

void TestAlbumAccent::readsALargeCoverSmall() {
    // Its colours are wanted, not its pixels, and a cover can have millions.
    QImage large(1200, 900, QImage::Format_RGB32);
    large.fill(QColor(0xd0, 0x30, 0x30));

    const QImage small = lw::style::smallArtwork(asPng(large));
    QCOMPARE(small.size(), QSize(256, 192));

    // One that is small already is left as it is.
    QCOMPARE(lw::style::smallArtwork(asPng(solid(QColor(0xd0, 0x30, 0x30)))).size(),
             solid(QColor(0xd0, 0x30, 0x30)).size());
    QVERIFY(lw::style::smallArtwork(QByteArrayLiteral("not a picture")).isNull());
}

QTEST_MAIN(TestAlbumAccent)

#include "tst_album_accent.moc"
