#include "view/quiet_ring_item.h"

#include <QConicalGradient>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRectF>

#include <algorithm>
#include <cmath>

namespace lw::view {

QuietRingItem::QuietRingItem(QQuickItem* parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);
}

qreal QuietRingItem::radius() const {
    return m_radius;
}

void QuietRingItem::setRadius(qreal radius) {
    if (qFuzzyCompare(m_radius, radius)) {
        return;
    }

    m_radius = radius;
    emit lookChanged();
    update();
}

qreal QuietRingItem::band() const {
    return m_band;
}

void QuietRingItem::setBand(qreal band) {
    if (qFuzzyCompare(m_band, band)) {
        return;
    }

    m_band = band;
    emit lookChanged();
    update();
}

QColor QuietRingItem::color() const {
    return m_color;
}

void QuietRingItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }

    m_color = color;
    emit lookChanged();
    update();
}

QColor QuietRingItem::colorTo() const {
    return m_colorTo;
}

void QuietRingItem::setColorTo(const QColor& color) {
    if (m_colorTo == color) {
        return;
    }

    m_colorTo = color;
    emit lookChanged();
    update();
}

bool QuietRingItem::gradient() const {
    return m_gradient;
}

void QuietRingItem::setGradient(bool gradient) {
    if (m_gradient == gradient) {
        return;
    }

    m_gradient = gradient;
    emit lookChanged();
    update();
}

qreal QuietRingItem::brightness() const {
    return m_brightness;
}

void QuietRingItem::setBrightness(qreal brightness) {
    if (qFuzzyCompare(m_brightness, brightness)) {
        return;
    }

    m_brightness = brightness;
    emit lookChanged();
    update();
}

void QuietRingItem::paint(QPainter* painter) {
    const qreal wide = width();
    const qreal tall = height();

    if (wide <= 1.0 || tall <= 1.0) {
        return;
    }

    // Across the smaller side, so a ring is a ring on any shape of item.
    const qreal side = std::min(wide, tall);
    const qreal radius = m_radius * side;
    const qreal band = std::max<qreal>(1.0, m_band * side);

    const QPointF middle(wide / 2.0, tall / 2.0);

    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);

    // Rings of the same circle, thinner and fainter the further from the
    // middle of the band they are. Twenty-four of them is a fade with no
    // edge in it, and it is painted once rather than every frame.
    for (int step = 0; step < kSteps; ++step) {
        const qreal along = (step + 0.5) / kSteps;

        // From the middle of the band out to both of its edges at once.
        const qreal away = (along - 0.5) * 2.0;
        const qreal at = radius + away * band;

        if (at <= 0.0) {
            continue;
        }

        // Brightest in the middle of the band, gone at its edges, which is
        // the shape the smoke has when it is not being blown about.
        const qreal weight = 1.0 - away * away;
        const qreal strength = std::clamp(weight * weight * m_brightness, 0.0, 1.0);

        if (strength <= 0.004) {
            continue;
        }

        QPen pen;
        pen.setWidthF(std::max<qreal>(1.0, band * 2.0 / kSteps + 1.0));
        pen.setCapStyle(Qt::FlatCap);

        if (m_gradient) {
            // Round the ring rather than across it, which is where the two
            // colours of a ring belong.
            QConicalGradient sweep(middle, 90.0);
            sweep.setColorAt(0.0, m_color);
            sweep.setColorAt(0.5, m_colorTo);
            sweep.setColorAt(1.0, m_color);

            pen.setBrush(QBrush(sweep));
        } else {
            pen.setColor(m_color);
        }

        painter->setOpacity(strength);
        painter->setPen(pen);
        painter->drawEllipse(middle, at, at);
    }

    painter->setOpacity(1.0);
}

}  // namespace lw::view
