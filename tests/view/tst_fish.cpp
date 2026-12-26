#include "view/dust_item.h"
#include "view/fish_item.h"
#include "view/flat_shapes.h"
#include "view/qml_types.h"

#include <QImage>
#include <QObject>
#include <QPointF>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QVector4D>

#include <cmath>
#include <memory>

using lw::view::DustItem;
using lw::view::FishItem;

namespace {

[[nodiscard]] double between(const QPointF& one, const QPointF& other) {
    return std::hypot(one.x() - other.x(), one.y() - other.y());
}

// One on a screen of 960 by 540, as the theme has it.
[[nodiscard]] std::unique_ptr<FishItem> fishOnAScreen() {
    auto fish = std::make_unique<FishItem>();
    fish->setSize(QSizeF(960, 540));
    fish->setMiddle(QPointF(480, 216));
    fish->setRoam(QSizeF(336, 119));
    fish->setLength(135);
    fish->setPace(0.24);
    fish->setScreenSize(QSize(960, 540));
    return fish;
}

}  // namespace

// The fish that swims over the wallpaper and across one of the screens, and the
// dust that a jet of smoke throws out. How they look is looked at; that the fish
// never jumps, stays where it belongs and takes its light from what it is over
// are numbers.
class TestFish : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void swimsWithoutAJump_data();
    void swimsWithoutAJump();
    void swimsBothWays();
    void isLitByTheLampItIsNear();
    void isLitByTheWallpaperItIsOver();
    void doesWithoutAWallpaper();
    void drawsEachOfItsLooks();
    void drawsNoDustBeforeTheSmokeComes();

private:
    // A picture of that thing alone on black, or none where there is no graphics card.
    [[nodiscard]] static QImage pictureOf(QQuickItem& item);
};

void TestFish::initTestCase() {
    lw::view::registerQmlTypes();
}

QImage TestFish::pictureOf(QQuickItem& item) {
    QQuickWindow window;
    window.setColor(Qt::black);
    window.resize(960, 540);
    item.setParentItem(window.contentItem());
    window.show();
    const QImage drawn = window.grabWindow();
    const bool card = QSGRendererInterface::isApiRhiBased(window.rendererInterface()->graphicsApi());
    item.setParentItem(nullptr);
    return card ? drawn : QImage();
}

void TestFish::swimsWithoutAJump_data() {
    QTest::addColumn<bool>("upright");
    QTest::newRow("on a wide screen") << false;
    QTest::newRow("on a tall screen") << true;
}

void TestFish::swimsWithoutAJump() {
    QFETCH(bool, upright);

    const auto fish = fishOnAScreen();
    fish->setUpright(upright);
    if (upright) {
        fish->setMiddle(QPointF(270, 384));
        fish->setRoam(QSizeF(113, 288));
    }

    // Ten minutes of it, a picture at a time: never further than its own length in a
    // second, and never standing still for long.
    QPointF last = fish->placeAt(0);
    QPointF second = last;
    for (int frame = 1; frame <= 36000; ++frame) {
        const QPointF now = fish->placeAt(frame / 60.0);
        QVERIFY2(between(now, last) < 135 * 1.5 / 60.0,
                 qPrintable(QStringLiteral("%1 at %2").arg(between(now, last)).arg(frame)));
        QVERIFY(std::abs(now.x() - fish->middle().x()) < fish->roam().width() * 1.35);
        QVERIFY(std::abs(now.y() - fish->middle().y()) < fish->roam().height() * 1.35);
        last = now;
        if (frame % 60 == 0) {
            QVERIFY2(between(now, second) > 4, qPrintable(QString::number(frame)));
            second = now;
        }
    }
}

// It gets about: to either side, and both ways.
void TestFish::swimsBothWays() {
    const auto fish = fishOnAScreen();
    double left = 0;
    double right = 0;
    int back = 0;
    int forth = 0;
    for (int second = 0; second < 240; ++second) {
        const double x = fish->placeAt(second).x() - fish->middle().x();
        left = std::min(left, x);
        right = std::max(right, x);
        (fish->placeAt(second + 0.1).x() - fish->middle().x() > x ? forth : back) += 1;
    }
    QVERIFY2(left < -200 && right > 200, qPrintable(QStringLiteral("%1 to %2").arg(left).arg(right)));
    QVERIFY(back > 60 && forth > 60);
}

void TestFish::isLitByTheLampItIsNear() {
    const auto fish = fishOnAScreen();
    fish->setDark(QColor(8, 6, 6));
    fish->setLamps({QVector4D(100, 270, 220, 1.0F), QVector4D(860, 270, 220, 1.0F)});
    fish->setLights({QColor(Qt::red), QColor(Qt::blue)});

    const QColor atRed = fish->lightAt(QPointF(100, 270));
    const QColor atBlue = fish->lightAt(QPointF(860, 270));
    const QColor off = fish->lightAt(QPointF(480, 20));
    QVERIFY(atRed.redF() > atRed.blueF() + 0.3F);
    QVERIFY(atBlue.blueF() > atBlue.redF() + 0.3F);
    QVERIFY(off.lightnessF() < atRed.lightnessF() && off.lightnessF() < atBlue.lightnessF());

    // From one to the other it changes little by little.
    QColor last = atRed;
    for (int x = 105; x <= 860; x += 5) {
        const QColor now = fish->lightAt(QPointF(x, 270));
        QVERIFY(std::abs(now.redF() - last.redF()) < 0.05F && std::abs(now.blueF() - last.blueF()) < 0.05F);
        last = now;
    }
}

void TestFish::isLitByTheWallpaperItIsOver() {
    QTemporaryDir folder;
    // Red on the left, green on the right, and the top of the right half blue: so that one
    // laid upside down or the wrong way round is found out.
    QImage paper(960, 540, QImage::Format_RGB32);
    for (int y = 0; y < paper.height(); ++y) {
        for (int x = 0; x < paper.width(); ++x) {
            paper.setPixelColor(x, y, x < 480 ? QColor(220, 20, 20) : y < 270 ? QColor(20, 20, 220) : QColor(20, 220, 20));
        }
    }
    const QString path = folder.filePath(QStringLiteral("paper.png"));
    QVERIFY(paper.save(path));

    const auto fish = fishOnAScreen();
    fish->setWallpaper(QUrl::fromLocalFile(path));
    QTRY_VERIFY(fish->hasWallpaper());

    const QColor left = fish->lightAt(QPointF(120, 270));
    const QColor above = fish->lightAt(QPointF(840, 60));
    const QColor below = fish->lightAt(QPointF(840, 480));
    QVERIFY2(left.red() > left.green() && left.red() > left.blue(), qPrintable(left.name()));
    QVERIFY2(above.blue() > above.red() && above.blue() > above.green(), qPrintable(above.name()));
    QVERIFY2(below.green() > below.red() && below.green() > below.blue(), qPrintable(below.name()));

    // No line in the picture is a line in the light.
    QColor last = fish->lightAt(QPointF(0, 480));
    for (int x = 5; x <= 960; x += 5) {
        const QColor now = fish->lightAt(QPointF(x, 480));
        QVERIFY2(std::abs(now.redF() - last.redF()) < 0.08F && std::abs(now.greenF() - last.greenF()) < 0.08F,
                 qPrintable(QStringLiteral("%1 and then %2 at %3").arg(last.name(), now.name()).arg(x)));
        last = now;
    }
}

// With no wallpaper it is a plain day, and where the picture cannot be read there is the
// colour behind it.
void TestFish::doesWithoutAWallpaper() {
    const auto fish = fishOnAScreen();
    QVERIFY(fish->lightAt(QPointF(480, 270)).lightnessF() > 0.05F);
    fish->setWallpaperGround(QColor(200, 40, 40));
    fish->setWallpaper(QUrl(QStringLiteral("file:///no/such/wallpaper.jpg")));
    QTRY_VERIFY(fish->hasWallpaper());
    const QColor light = fish->lightAt(QPointF(480, 270));
    QVERIFY2(light.redF() > light.blueF() + 0.2F, qPrintable(light.name()));
}

void TestFish::drawsEachOfItsLooks() {
    QList<QImage> pictures;
    for (const char* look : {"leaves", "paper", "threads"}) {
        const auto fish = fishOnAScreen();
        fish->setLook(QString::fromLatin1(look));
        fish->setBody(QColor(0x2a, 0x5c, 0xf0));
        fish->setFins(QColor(0xe8, 0x54, 0x1c));
        fish->setTips(QColor(0xff, 0xb5, 0x2e));
        fish->setBright(1.05);

        // On its way and in the tightest of its turns.
        for (const double at : {4.0, 12.5, 15.0, 20.0, 47.0}) {
            fish->setTime(at);
            const QImage drawn = pictureOf(*fish);
            if (drawn.isNull()) {
                QSKIP("No graphics card to draw it with.");
            }
            int body = 0;
            int fins = 0;
            QRect room;
            for (int y = 0; y < drawn.height(); ++y) {
                for (int x = 0; x < drawn.width(); ++x) {
                    const QColor c = drawn.pixelColor(x, y);
                    if (c.value() < 24) {
                        continue;
                    }
                    room |= QRect(x, y, 1, 1);
                    body += c.blue() > c.red() + 30 ? 1 : 0;
                    fins += c.red() > c.blue() + 30 ? 1 : 0;
                }
            }
            const QString where = QStringLiteral("%1 at %2: %3 by %4, %5 and %6").arg(QLatin1String(look)).arg(at)
                                      .arg(room.width()).arg(room.height()).arg(body).arg(fins);
            QVERIFY2(body > 400 && fins > 400, qPrintable(where));
            // As long as a body and a tail, and no stray shape far off.
            QVERIFY2(room.width() < 135 * 2.6 && room.height() < 135 * 2.6, qPrintable(where));
            QVERIFY2(room.adjusted(-60, -60, 60, 60).contains(fish->placeAt(at).toPoint()), qPrintable(where));
            if (at == 4.0) {
                pictures.append(drawn);
            }
        }
    }
    QVERIFY(pictures[0] != pictures[1] && pictures[1] != pictures[2] && pictures[0] != pictures[2]);
}

void TestFish::drawsNoDustBeforeTheSmokeComes() {
    DustItem dust;
    dust.setSize(QSizeF(960, 540));
    dust.setColor(QColor(0xff, 0x5a, 0x14));

    const auto specks = [&](double time) {
        dust.setTime(time);
        const QImage drawn = pictureOf(dust);
        int lit = drawn.isNull() ? -1 : 0;
        for (int y = 0; y < drawn.height(); ++y) {
            for (int x = 0; x < drawn.width(); ++x) {
                lit += drawn.pixelColor(x, y).value() > 20 ? 1 : 0;
            }
        }
        return lit;
    };
    if (specks(2.6) < 0) {
        QSKIP("No graphics card to draw it with.");
    }
    QCOMPARE(specks(0), 0);
    QVERIFY(specks(2.6) > 100);

    // However long it goes on there is some, and never a cloud of it.
    for (const double at : {4.1, 4.3, 12.0, 60.0, 600.0}) {
        const int lit = specks(at);
        QVERIFY2(lit > 60 && lit < 960 * 540 / 50, qPrintable(QStringLiteral("%1 at %2").arg(lit).arg(at)));
    }
}

QTEST_MAIN(TestFish)

#include "tst_fish.moc"
