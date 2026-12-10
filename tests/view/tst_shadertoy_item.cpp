#include "view/shadertoy_item.h"

#include <QObject>
#include <QSignalSpy>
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
    item.setBufferA(QStringLiteral("builtin:tunnel"));
    QCOMPARE(item.fixedColorBufferWidth(), 0);
    QCOMPARE(item.fixedColorBufferHeight(), 0);

    // And without it again, small.
    item.setBufferA(QString{});
    QCOMPARE(item.fixedColorBufferWidth(), 960);
}

void TestShadertoyItem::readsBothShadersOfATwoPassOne() {
    ShadertoyItem item;
    item.setShader(QStringLiteral("builtin:tunnel_blur"));
    const int before = item.codeVersion();
    item.setBufferA(QStringLiteral("builtin:tunnel"));

    QVERIFY(item.codeVersion() != before);
    QVERIFY(item.code().contains("iChannel0"));
    QVERIFY(item.bufferCode().contains("mainImage"));
    QVERIFY(item.error().isEmpty());
}

void TestShadertoyItem::drawsNothingWhenBufferACannotBeRead() {
    ShadertoyItem item;
    item.setShader(QStringLiteral("builtin:tunnel_blur"));
    item.setBufferA(QStringLiteral("builtin:no_such_shader"));

    // Not the picture alone, reading a black Buffer A as if all were well:
    // nothing, and why.
    QVERIFY(item.code().isEmpty());
    QVERIFY(item.bufferCode().isEmpty());
    QVERIFY(item.error().startsWith(QStringLiteral("Buffer A:")));
}

QTEST_MAIN(TestShadertoyItem)
#include "tst_shadertoy_item.moc"
