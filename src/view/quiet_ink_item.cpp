#include "view/quiet_ink_item.h"

#include <QBrush>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QRadialGradient>
#include <QRandomGenerator>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::view {
namespace {

// Settled rather than taken from the machine, so the same still picture is
// drawn on two screens and twice on one.
[[nodiscard]] QRandomGenerator settledRandom() {
    return QRandomGenerator(0x1bceef73U);
}

}  // namespace

QuietInkItem::QuietInkItem(QQuickItem* parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);
}

QColor QuietInkItem::paper() const {
    return m_paper;
}

void QuietInkItem::setPaper(const QColor& paper) {
    if (m_paper == paper) {
        return;
    }

    m_paper = paper;
    emit lookChanged();
    update();
}

QColor QuietInkItem::color() const {
    return m_color;
}

void QuietInkItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }

    m_color = color;
    emit lookChanged();
    update();
}

QColor QuietInkItem::colorTo() const {
    return m_colorTo;
}

void QuietInkItem::setColorTo(const QColor& color) {
    if (m_colorTo == color) {
        return;
    }

    m_colorTo = color;
    emit lookChanged();
    update();
}

bool QuietInkItem::gradient() const {
    return m_gradient;
}

void QuietInkItem::setGradient(bool gradient) {
    if (m_gradient == gradient) {
        return;
    }

    m_gradient = gradient;
    emit lookChanged();
    update();
}

qreal QuietInkItem::strength() const {
    return m_strength;
}

void QuietInkItem::setStrength(qreal strength) {
    if (qFuzzyCompare(m_strength, strength)) {
        return;
    }

    m_strength = strength;
    emit lookChanged();
    update();
}

qreal QuietInkItem::reach() const {
    return m_reach;
}

void QuietInkItem::setReach(qreal reach) {
    if (qFuzzyCompare(m_reach, reach)) {
        return;
    }

    m_reach = reach;
    emit lookChanged();
    update();
}

void QuietInkItem::paint(QPainter* painter) {
    const qreal wide = width();
    const qreal tall = height();

    if (wide <= 1.0 || tall <= 1.0) {
        return;
    }

    const qreal side = std::min(wide, tall);
    const QPointF middle(wide / 2.0, tall / 2.0);

    painter->setRenderHint(QPainter::Antialiasing, true);

    // The paper, where it is not already there.
    if (m_paper.alpha() > 0) {
        painter->fillRect(0, 0, static_cast<int>(wide), static_cast<int>(tall), m_paper);
    }

    QRandomGenerator random = settledRandom();

    // The strands first, so the core is laid over where they meet it.
    for (int strand = 0; strand < kStrands; ++strand) {
        const qreal turn = random.generateDouble() * 2.0 * std::numbers::pi;
        const qreal reach = side * m_reach * (0.25 + 0.75 * random.generateDouble());
        const qreal curl = (random.generateDouble() - 0.5) * 2.6;
        const qreal wobble = (random.generateDouble() - 0.5) * 0.9;

        QPainterPath path(middle);

        for (int step = 1; step <= kStepsPerStrand; ++step) {
            const qreal along = static_cast<qreal>(step) / kStepsPerStrand;

            // Curling away rather than going straight: the angle turns
            // with the distance, which is what a filament in a flow does.
            const qreal angle = turn + curl * along * along + wobble * std::sin(along * 5.0);
            const qreal away = reach * std::pow(along, 0.8);

            path.lineTo(middle.x() + std::cos(angle) * away, middle.y() + std::sin(angle) * away);
        }

        // Thin, and thinner and fainter the further out it goes. Painted
        // in a few pieces so it can fade along its length.
        const QColor ink = m_gradient && strand % 2 == 1 ? m_colorTo : m_color;

        for (int piece = 0; piece < 4; ++piece) {
            const qreal from = static_cast<qreal>(piece) / 4.0;
            const qreal fade = 1.0 - from;

            QPen pen(ink);
            pen.setWidthF(std::max<qreal>(0.6, side * 0.004 * fade));
            pen.setCapStyle(Qt::RoundCap);

            painter->setOpacity(std::clamp(m_strength * 0.55 * fade * fade, 0.0, 1.0));
            painter->setPen(pen);

            // The piece of the path this covers, walked rather than cut,
            // because a path has no cheap way to be cut up.
            QPainterPath part;
            const int first = static_cast<int>(from * kStepsPerStrand);
            const int last = std::min(kStepsPerStrand, first + kStepsPerStrand / 4 + 1);

            for (int step = first; step <= last; ++step) {
                const QPointF at = path.elementAt(std::min(step, path.elementCount() - 1));
                if (step == first) {
                    part.moveTo(at);
                } else {
                    part.lineTo(at);
                }
            }

            painter->drawPath(part);
        }
    }

    // And the core: dense in the middle and gone by its edge.
    const qreal core = side * 0.1;

    QRadialGradient dense(middle, core);
    dense.setColorAt(0.0, m_color);
    dense.setColorAt(0.45, m_color);

    QColor edge = m_color;
    edge.setAlpha(0);
    dense.setColorAt(1.0, edge);

    painter->setOpacity(std::clamp(m_strength, 0.0, 1.0));
    painter->setPen(Qt::NoPen);
    painter->setBrush(QBrush(dense));
    painter->drawEllipse(middle, core, core);

    painter->setOpacity(1.0);
}

}  // namespace lw::view
