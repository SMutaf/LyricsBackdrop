#include "sample_cover.h"

#include <QColor>
#include <QList>
#include <QPainter>
#include <QPointF>
#include <QRectF>
#include <QtMath>

#include <algorithm>
#include <array>

namespace {

const QColor kGround(0xf5, 0xf5, 0xf5);
const QColor kInk(0x00, 0x00, 0x00);

// Above and below the clef, against the size of the picture.
constexpr double kRoom = 0.1;

// Drawn this many times larger and made smaller, for its edges.
constexpr int kFiner = 3;

// One curve of the pen, from where the one before it ended, and how thick the
// line is where it ends.
struct Stroke {
    QPointF leaving;
    QPointF arriving;
    QPointF end;
    double width;
};

// The clef as it is written, from inside the curl round the line it names out
// to the dot at its foot. One is the space between two lines of a staff, and
// down is more.
const QPointF kStart(-0.20, 0.50);
constexpr double kStartWidth = 0.30;
const std::array<Stroke, 12> kStrokes = {{
    {{-0.46, 0.40}, {-0.60, 0.22}, {-0.60, -0.02}, 0.36},
    {{-0.60, -0.42}, {-0.26, -0.72}, {0.20, -0.72}, 0.42},
    {{0.72, -0.72}, {1.12, -0.30}, {1.12, 0.24}, 0.52},
    {{1.12, 0.80}, {0.62, 1.22}, {0.00, 1.22}, 0.42},
    {{-0.86, 1.22}, {-1.50, 0.62}, {-1.50, -0.22}, 0.58},
    {{-1.50, -1.15}, {-0.74, -1.81}, {-0.10, -2.45}, 0.44},
    {{0.40, -2.95}, {0.74, -3.32}, {0.74, -3.80}, 0.46},
    {{0.74, -4.22}, {0.58, -4.52}, {0.34, -4.52}, 0.30},
    {{0.04, -4.52}, {-0.16, -4.10}, {-0.16, -3.55}, 0.42},
    {{-0.16, -2.70}, {0.36, 0.60}, {0.50, 1.60}, 0.42},
    {{0.60, 2.32}, {0.36, 2.72}, {-0.02, 2.72}, 0.38},
    {{-0.38, 2.72}, {-0.62, 2.48}, {-0.62, 2.14}, 0.30},
}};
const QPointF kDot(-0.39, 2.14);
constexpr double kDotWidth = 0.76;

[[nodiscard]] QRectF round(const QPointF& middle, double width) {
    return {middle.x() - width / 2.0, middle.y() - width / 2.0, width, width};
}

// The pen's nib at every step of the way: the line is as thick as it says
// everywhere, and its ends are round.
[[nodiscard]] QList<QRectF> written() {
    constexpr int kSteps = 400;
    QList<QRectF> nibs;
    QPointF from = kStart;
    double width = kStartWidth;
    for (const Stroke& stroke : kStrokes) {
        for (int step = 0; step < kSteps; ++step) {
            const double t = static_cast<double>(step) / kSteps;
            const double u = 1.0 - t;
            const double eased = (1.0 - qCos(M_PI * t)) / 2.0;
            nibs.append(round(from * (u * u * u) + stroke.leaving * (3.0 * u * u * t) +
                                  stroke.arriving * (3.0 * u * t * t) + stroke.end * (t * t * t),
                              width * (1.0 - eased) + stroke.width * eased));
        }
        from = stroke.end;
        width = stroke.width;
    }
    nibs.append(round(kDot, kDotWidth));
    return nibs;
}

}  // namespace

QImage drawnSampleCover(int size) {
    const QList<QRectF> nibs = written();
    QRectF all = nibs.first();
    for (const QRectF& nib : nibs) {
        all = all.united(nib);
    }

    const int side = size * kFiner;
    QImage image(side, side, QImage::Format_RGB32);
    image.fill(kGround);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(kInk);
    painter.translate(side / 2.0, side / 2.0);
    const double scale = side * (1.0 - 2.0 * kRoom) / all.height();
    painter.scale(scale, scale);
    painter.translate(-all.center());
    for (const QRectF& nib : nibs) {
        painter.drawEllipse(nib);
    }
    painter.end();
    return image.scaled(size, size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}
