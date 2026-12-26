#include "view/qml_types.h"
#include "view/statue.h"
#include "view/statue_item.h"

#include <QColor>
#include <QHash>
#include <QImage>
#include <QPointF>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QString>
#include <QTest>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <numbers>
#include <vector>

using lw::view::Statue;
using lw::view::StatueItem;

namespace {

constexpr double kRound = 2.0 * std::numbers::pi;

// As high as she is on a usual display.
constexpr Statue::View kView{972.0, QPointF(330, 533.5)};

struct Laid {
    std::vector<Statue::Corner> corners;
    std::vector<quint32> leaves;
    std::size_t below = 0;
};

[[nodiscard]] Laid laid(const Statue& statue, double turn, double time = 0.0, double wind = 0.0) {
    Laid made;
    made.below = statue.lay(kView, turn, time, wind, made.corners, made.leaves);
    return made;
}

// The stretches of the leaves in the order they are drawn, each by its first corner.
[[nodiscard]] std::vector<quint32> stretchesOf(const Laid& made) {
    std::vector<quint32> found;
    for (std::size_t i = 0; i < made.leaves.size(); i += 6) {
        found.push_back(made.leaves[i]);
    }
    return found;
}

// How much of the display a stretch covers, in pixels, and none where it is twisted so that
// as much of the one side of it is seen as of the other.
[[nodiscard]] double coveredBy(const Laid& made, quint32 stretch) {
    const std::array corners{made.corners[stretch], made.corners[stretch + 1], made.corners[stretch + 3],
                             made.corners[stretch + 2]};
    double twice = 0.0;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const Statue::Corner& a = corners[i];
        const Statue::Corner& b = corners[(i + 1) % corners.size()];
        twice += static_cast<double>(a.x) * b.y - static_cast<double>(b.x) * a.y;
    }
    return std::abs(twice) / 2.0;
}

}  // namespace

// The statue made of leaves. How she looks is looked at; that nothing of her comes or goes
// at once as she turns, which is what the eye goes to, is said here.
class TestStatue : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();

    void keepsInTheRoomThereIsForHer();
    void changesThePlaceOfALeafOnlyWhereItIsSeenOnItsEdge();
    void movesOnlyHerClothInTheWind();
    void isDrawnWithoutAnythingComingOrGoingAtOnce();
};

void TestStatue::initTestCase() {
    // A window behind another one is made to wait before every picture otherwise.
    qputenv("QT_D3D_MAX_FRAME_LATENCY", "0");
    lw::view::registerQmlTypes();
}

// The screen draws a strip of the display around her, and no more.
void TestStatue::keepsInTheRoomThereIsForHer() {
    const Statue statue;
    QVERIFY(statue.leafCount() > 60);
    for (int step = 0; step < 120; ++step) {
        const Laid made = laid(statue, step * kRound / 120, step * 0.7, 1.0);
        for (const Statue::Corner& corner : made.corners) {
            QVERIFY(std::isfinite(corner.x) && std::isfinite(corner.y) && std::isfinite(corner.near));
            QVERIFY2(std::abs(corner.x - kView.middle.x()) < 0.335 * kView.unit, qPrintable(QString::number(corner.x)));
            QVERIFY2(corner.y > 20 && corner.y < 1080, qPrintable(QString::number(corner.y)));
            QVERIFY(std::abs(corner.near) < 1.0F);
        }
    }
}

// All round, by what she turns in one picture: the leaves are laid over one another in the
// same order. Only a stretch that turns its other side to the display goes to another
// place in it, and then there is next to nothing to be seen of it.
void TestStatue::changesThePlaceOfALeafOnlyWhereItIsSeenOnItsEdge() {
    const Statue statue;
    Laid last = laid(statue, 0.0);

    double most = 0.0;
    int changes = 0;
    for (int step = 1; step <= 1600; ++step) {
        const Laid now = laid(statue, step * kRound / 1600);
        QCOMPARE(now.corners.size(), last.corners.size());

        const auto sideOf = [](const Laid& made) {
            QHash<quint32, bool> below;
            for (std::size_t i = 0; i < made.leaves.size(); i += 6) {
                below.insert(made.leaves[i], i < made.below);
            }
            return below;
        };
        const QHash<quint32, bool> had = sideOf(last);
        const QHash<quint32, bool> has = sideOf(now);
        const auto stays = [&](quint32 stretch) {
            return had.contains(stretch) && has.contains(stretch) && had[stretch] == has[stretch];
        };
        const auto staying = [&](const Laid& made) {
            std::vector<quint32> found = stretchesOf(made);
            std::erase_if(found, [&](quint32 stretch) { return !stays(stretch); });
            return found;
        };
        QVERIFY2(staying(last) == staying(now), qPrintable(QStringLiteral("at step %1").arg(step)));

        for (const std::vector<quint32>& all : {stretchesOf(last), stretchesOf(now)}) {
            for (const quint32 stretch : all) {
                if (!stays(stretch)) {
                    most = std::max(most, std::min(coveredBy(last, stretch), coveredBy(now, stretch)));
                    ++changes;
                }
            }
        }
        last = now;
    }
    QVERIFY(changes > 0);
    QVERIFY2(most < 60, qPrintable(QStringLiteral("%1 pixels of one").arg(most)));
}

void TestStatue::movesOnlyHerClothInTheWind() {
    const Statue statue;
    const Laid calm = laid(statue, 0.3, 2.0, 0.0);
    const Laid windy = laid(statue, 0.3, 2.0, 1.0);
    QCOMPARE(windy.corners.size(), calm.corners.size());

    double cloth = 0.0;
    for (std::size_t i = 0; i < calm.corners.size(); ++i) {
        const double moved = std::hypot(calm.corners[i].x - windy.corners[i].x, calm.corners[i].y - windy.corners[i].y);
        // Her hips and all that is above them.
        if (calm.corners[i].y < 420.0F) {
            QVERIFY2(moved < 0.5, qPrintable(QString::number(moved)));
        }
        cloth = std::max(cloth, moved);
    }
    QVERIFY2(cloth > 4 && cloth < 60, qPrintable(QString::number(cloth)));
}

// As it is seen: from one picture to the next no part of her as large as a word's dot
// changes by much, on the way there and back that she takes on the screen.
void TestStatue::isDrawnWithoutAnythingComingOrGoingAtOnce() {
    QQuickWindow window;
    window.setColor(Qt::white);
    window.resize(360, 540);
    StatueItem statue(window.contentItem());
    statue.setSize(QSizeF(360, 540));
    statue.setUnit(486);
    statue.setMiddle(QPointF(180, 272));
    window.show();
    // A window that is not on a display yet gets a graphics device of its own for every picture.
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    const auto drawnAt = [&](double turn) {
        statue.setTurned(turn);
        return window.grabWindow().convertToFormat(QImage::Format_RGB32);
    };
    QImage last = drawnAt(-0.62);
    if (!QSGRendererInterface::isApiRhiBased(window.rendererInterface()->graphicsApi())) {
        QSKIP("No graphics card to draw her with.");
    }

    // She is there, and only there. Without her colours she is red on white.
    const auto red = [](const QImage& picture, double x, double y) {
        const QRgb at = picture.pixel(qRound(x * (picture.width() - 1)), qRound(y * (picture.height() - 1)));
        return qRed(at) - qGreen(at);
    };
    QVERIFY(qGreen(last.pixel(last.width() / 2, qRound(last.height() * 0.65))) < 40);
    QVERIFY(red(last, 0.5, 0.35) > 5);
    for (const QPointF& corner : {QPointF(0, 0), QPointF(1, 0), QPointF(0, 1), QPointF(1, 1)}) {
        QCOMPARE(last.pixelColor(qRound(corner.x() * (last.width() - 1)), qRound(corner.y() * (last.height() - 1))),
                 QColor(Qt::white));
    }

    constexpr int kDot = 12;
    double most = 0.0;
    double at = 0.0;
    for (double turn = -0.61; turn < 0.70; turn += 0.01) {
        const QImage now = drawnAt(turn);
        QCOMPARE(now.size(), last.size());
        for (int y = 0; y + kDot <= now.height(); y += kDot) {
            for (int x = 0; x + kDot <= now.width(); x += kDot) {
                int sum = 0;
                for (int j = y; j < y + kDot; ++j) {
                    for (int i = x; i < x + kDot; ++i) {
                        sum += std::abs(qGreen(now.pixel(i, j)) - qGreen(last.pixel(i, j))) +
                               std::abs(qRed(now.pixel(i, j)) - qRed(last.pixel(i, j)));
                    }
                }
                const double changed = sum / (2.0 * kDot * kDot);
                if (changed > most) {
                    most = changed;
                    at = turn;
                }
            }
        }
        last = now;
    }
    QVERIFY2(most > 1 && most < 35, qPrintable(QStringLiteral("%1 at %2").arg(most).arg(at)));
}

QTEST_MAIN(TestStatue)

#include "tst_statue.moc"
