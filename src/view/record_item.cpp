#include "view/record_item.h"

#include <QBrush>
#include <QPainter>
#include <QPen>
#include <QRadialGradient>
#include <QRectF>

#include <algorithm>

namespace lw::view {
namespace {

// How far apart the grooves are, as a share of the record's width. Fine
// enough to read as grooves rather than as rings, and never so fine that
// they turn into a flat grey.
constexpr qreal kGrooveSpacing = 0.004;

// Where the grooves run: in from the rim, out to the label.
constexpr qreal kOutermostGroove = 0.985;
constexpr qreal kInnermostGroove = RecordItem::kLabelShare + 0.03;

constexpr int kMostGrooves = 400;

[[nodiscard]] QColor lifted(const QColor& base, int by) {
    return QColor::fromHsl(base.hslHue() < 0 ? 0 : base.hslHue(),
                           base.hslSaturation(),
                           std::clamp(base.lightness() + by, 0, 255),
                           base.alpha());
}

}  // namespace

RecordItem::RecordItem(QQuickItem* parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);

    // Painted once into a texture and turned by the graphics card from then
    // on. The default target is an image the scene graph uploads, which is
    // what this wants: a framebuffer of its own would be a second surface
    // per record, and on a machine drawing offscreen it is not always there
    // to be had.
}

QColor RecordItem::discColor() const {
    return m_discColor;
}

void RecordItem::setDiscColor(const QColor& color) {
    if (m_discColor == color) {
        return;
    }

    m_discColor = color;
    emit lookChanged();
    update();
}

QColor RecordItem::labelColor() const {
    return m_labelColor;
}

void RecordItem::setLabelColor(const QColor& color) {
    if (m_labelColor == color) {
        return;
    }

    m_labelColor = color;
    emit lookChanged();
    update();
}

void RecordItem::paint(QPainter* painter) {
    const qreal side = std::min(width(), height());
    if (side <= 1.0) {
        return;
    }

    painter->setRenderHint(QPainter::Antialiasing, true);

    const QPointF middle(width() / 2.0, height() / 2.0);
    const qreal radius = side / 2.0;

    // The vinyl, a little lighter towards the rim: a flat circle reads as a
    // hole in the wallpaper rather than as something lying on it.
    QRadialGradient vinyl(middle, radius);
    vinyl.setColorAt(0.0, lifted(m_discColor, 6));
    vinyl.setColorAt(0.72, m_discColor);
    vinyl.setColorAt(1.0, lifted(m_discColor, 10));

    painter->setPen(Qt::NoPen);
    painter->setBrush(vinyl);
    painter->drawEllipse(middle, radius, radius);

    // The grooves. Each one is a ring a hair lighter than the vinyl, and
    // every few of them a little lighter still, which is what gives a record
    // its banding without anything being drawn for it.
    const int grooves = std::min(
        kMostGrooves, static_cast<int>((kOutermostGroove - kInnermostGroove) / kGrooveSpacing));

    const qreal thickness = std::max<qreal>(0.5, radius * kGrooveSpacing * 0.45);

    for (int index = 0; index < grooves; ++index) {
        const qreal along = static_cast<qreal>(index) / std::max(1, grooves - 1);
        const qreal at =
            radius * (kOutermostGroove - along * (kOutermostGroove - kInnermostGroove));

        const bool banded = index % 9 == 0;
        QColor groove = lifted(m_discColor, banded ? 26 : 14);
        groove.setAlphaF(banded ? 0.55 : 0.38);

        painter->setPen(QPen(groove, thickness));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(middle, at, at);
    }

    // The paper label, and the hole in the middle of it.
    const qreal labelRadius = radius * kLabelShare;

    QRadialGradient paper(middle, labelRadius);
    paper.setColorAt(0.0, lifted(m_labelColor, 8));
    paper.setColorAt(1.0, m_labelColor);

    painter->setPen(Qt::NoPen);
    painter->setBrush(paper);
    painter->drawEllipse(middle, labelRadius, labelRadius);

    // A ring around the paper, where it is stuck down.
    QColor edge = lifted(m_labelColor, -30);
    edge.setAlphaF(0.5);
    painter->setPen(QPen(edge, std::max<qreal>(1.0, radius * 0.004)));
    painter->setBrush(Qt::NoBrush);
    painter->drawEllipse(middle, labelRadius, labelRadius);

    const qreal spindle = radius * kSpindleShare;
    painter->setPen(Qt::NoPen);
    painter->setBrush(lifted(m_discColor, -8));
    painter->drawEllipse(middle, spindle, spindle);
}

}  // namespace lw::view
