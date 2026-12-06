#include "view/quiet_lights_item.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPointF>

#include <algorithm>
#include <cmath>

namespace lw::view {

QuietLightsItem::QuietLightsItem(QQuickItem* parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);

    // Whatever changed while it was hidden is painted the moment it is
    // shown, and not before.
    connect(this, &QQuickItem::visibleChanged, this, [this] {
        if (isVisible()) {
            update();
        }
    });
}

void QuietLightsItem::repaint() {
    // A hidden item is still asked to paint by the scene graph if it is told
    // something changed: Qt hides an item by turning its opacity down, not by
    // leaving it out. A screen-sized painting is tens of milliseconds, and
    // the shader's rig sits beside this one hidden every frame, so a change
    // that arrives while this is hidden is kept until it is shown.
    if (isVisible()) {
        update();
    }
}

int QuietLightsItem::count() const {
    return m_count;
}

void QuietLightsItem::setCount(int count) {
    const int wanted = std::clamp(count, 0, kMostBeams);
    if (m_count == wanted) {
        return;
    }

    m_count = wanted;
    emit lookChanged();
    repaint();
}

qreal QuietLightsItem::beamWidth() const {
    return m_beamWidth;
}

void QuietLightsItem::setBeamWidth(qreal width) {
    if (qFuzzyCompare(m_beamWidth, width)) {
        return;
    }

    m_beamWidth = width;
    emit lookChanged();
    repaint();
}

QColor QuietLightsItem::color() const {
    return m_color;
}

void QuietLightsItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }

    m_color = color;
    emit lookChanged();
    repaint();
}

QColor QuietLightsItem::washColor() const {
    return m_washColor;
}

void QuietLightsItem::setWashColor(const QColor& color) {
    if (m_washColor == color) {
        return;
    }

    m_washColor = color;
    emit lookChanged();
    repaint();
}

qreal QuietLightsItem::wash() const {
    return m_wash;
}

void QuietLightsItem::setWash(qreal wash) {
    if (qFuzzyCompare(m_wash, wash)) {
        return;
    }

    m_wash = wash;
    emit lookChanged();
    repaint();
}

qreal QuietLightsItem::brightness() const {
    return m_brightness;
}

void QuietLightsItem::setBrightness(qreal brightness) {
    if (qFuzzyCompare(m_brightness, brightness)) {
        return;
    }

    m_brightness = brightness;
    emit lookChanged();
    repaint();
}

void QuietLightsItem::paint(QPainter* painter) {
    const qreal wide = width();
    const qreal tall = height();

    if (wide <= 1.0 || tall <= 1.0) {
        return;
    }

    painter->setPen(Qt::NoPen);

    const qreal bright = std::clamp<qreal>(m_brightness, 0.0, 1.0);

    // The wash along the bottom, first, so the beams land in it.
    if (m_wash > 0.0) {
        QColor glow = m_washColor;
        glow.setAlphaF(static_cast<float>(std::clamp<qreal>(m_wash * bright * 0.8, 0.0, 1.0)));

        QColor none = m_washColor;
        none.setAlphaF(0.0F);

        QLinearGradient up(QPointF(0.0, tall), QPointF(0.0, tall * 0.5));
        up.setColorAt(0.0, glow);
        up.setColorAt(1.0, none);

        painter->fillRect(QRectF(0.0, tall * 0.5, wide, tall * 0.5), up);
    }

    // The heads, hung along the top the way the real rig hangs them and
    // leaning in a little, each a soft wedge fading down the screen.
    const qreal spread = std::tan(std::clamp<qreal>(m_beamWidth, 0.01, 0.6)) * 1.6;

    for (int beam = 0; beam < m_count; ++beam) {
        const qreal across = m_count <= 1 ? 0.5 : 0.1 + 0.8 * beam / (m_count - 1);
        const qreal aim = (0.5 - across) * 0.7;

        const QPointF from(across * wide, -0.03 * tall);
        const qreal reach = tall * 1.1;

        const QPointF way(std::sin(aim), std::cos(aim));
        const QPointF side(way.y(), -way.x());

        const QPointF end = from + way * reach;
        const qreal half = reach * spread;

        QPainterPath wedge;
        wedge.moveTo(from);
        wedge.lineTo(end + side * half);
        wedge.lineTo(end - side * half);
        wedge.closeSubpath();

        QColor lit = m_color;
        lit.setAlphaF(static_cast<float>(std::clamp<qreal>(bright * 0.45, 0.0, 1.0)));

        QColor none = m_color;
        none.setAlphaF(0.0F);

        QLinearGradient down(from, end);
        down.setColorAt(0.0, lit);
        down.setColorAt(1.0, none);

        painter->fillPath(wedge, down);
    }
}

}  // namespace lw::view
