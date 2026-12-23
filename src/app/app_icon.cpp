#include "app/app_icon.h"

#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QRectF>
#include <QtMath>

#include <array>

namespace lw::app {
namespace {

const QColor kGround(0xf5, 0xf5, 0xf5);

// The top line's, the middle one's and the bottom one's.
const std::array<QColor, 3> kInks = {
    QColor(0xb5, 0xb5, 0xb5), QColor(0x81, 0x81, 0x81), QColor(0x00, 0x00, 0x00)};

// Against the size of the picture: how round the plate's corners are, the room
// at the sides, how high a line is, the gap between two, how much further on
// each starts than the one above it, and how long the short ones are. The
// middle one is the longest, and reaches from its start to the room at the
// right.
constexpr double kCorner = 0.2;
constexpr double kMargin = 0.109;
constexpr double kHeight = 0.1133;
constexpr double kGap = 0.0938;
constexpr double kStep = 0.0879;
constexpr double kFirst = 0.42;
constexpr double kLast = 0.488;

// Up to this size a line is made a little heavier than it is in the large
// picture, or it would be a hairline.
constexpr int kSmall = 64;

}  // namespace

QList<QRect> appIconLines(int size) {
    // Two at a time, so that what is left over above and below is even too.
    const double pairs = size * kHeight / 2.0 + (size <= kSmall ? 0.2 : 0.0);
    const int height = 2 * qMax(1, qRound(pairs));
    const int gap = qMax(2, qRound(size * kGap));
    const int margin = qRound(size * kMargin);
    const int step = qRound(size * kStep);
    const int top = (size - 3 * height - 2 * gap) / 2;

    const std::array<int, 3> lengths = {
        qRound(size * kFirst), size - 2 * margin - step, qRound(size * kLast)};
    QList<QRect> lines;
    for (int each = 0; each < 3; ++each) {
        lines.append(QRect(margin + each * step, top + each * (height + gap),
                           lengths.at(static_cast<size_t>(each)), height));
    }
    return lines;
}

QImage drawnAppIcon(int size) {
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(kGround);
    painter.drawRoundedRect(QRectF(0, 0, size, size), size * kCorner, size * kCorner);

    const QList<QRect> lines = appIconLines(size);
    for (qsizetype each = 0; each < lines.size(); ++each) {
        const QRectF line = lines.at(each);
        painter.setBrush(kInks.at(static_cast<size_t>(each)));
        painter.drawRoundedRect(line, line.height() / 2.0, line.height() / 2.0);
    }
    return image;
}

QList<int> appIconSizes() {
    return {16, 20, 24, 28, 32, 40, 48, 64, 128, 256};
}

QIcon appIcon() {
    QIcon icon;
    for (const int size : appIconSizes()) {
        icon.addPixmap(QPixmap::fromImage(drawnAppIcon(size)));
    }
    return icon;
}

}  // namespace lw::app
