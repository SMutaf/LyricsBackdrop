#include "view/pixel_heart_item.h"

#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <cmath>

namespace lw::view {

namespace {

// How many numbers make one square: across, down, side, shade, how much.
constexpr int kNumbersPerSquare = 5;

[[nodiscard]] QColor shifted(const QColor& from, qreal value, qreal saturation, qreal hueTurn) {
    float h = 0.0F;
    float s = 0.0F;
    float v = 0.0F;
    float a = 0.0F;
    from.getHsvF(&h, &s, &v, &a);
    if (h < 0.0F) {
        h = 0.0F;
    }
    h = static_cast<float>(std::fmod(h + hueTurn + 1.0, 1.0));
    s = static_cast<float>(std::clamp<qreal>(s * saturation, 0.0, 1.0));
    v = static_cast<float>(std::clamp<qreal>(v * value, 0.0, 1.0));
    return QColor::fromHsvF(h, s, v, a);
}

}  // namespace

PixelHeartItem::PixelHeartItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
}

QList<qreal> PixelHeartItem::squares() const {
    return m_squares;
}

void PixelHeartItem::setSquares(const QList<qreal>& squares) {
    m_squares = squares;
    emit squaresChanged();
    update();
}

qreal PixelHeartItem::pixelSize() const {
    return m_pixelSize;
}

void PixelHeartItem::setPixelSize(qreal pixelSize) {
    if (qFuzzyCompare(m_pixelSize, pixelSize)) {
        return;
    }
    m_pixelSize = pixelSize;
    emit squaresChanged();
    update();
}

QPointF PixelHeartItem::middle() const {
    return m_middle;
}

void PixelHeartItem::setMiddle(QPointF middle) {
    if (m_middle == middle) {
        return;
    }
    m_middle = middle;
    emit squaresChanged();
    update();
}

QColor PixelHeartItem::color() const {
    return m_color;
}

void PixelHeartItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit colorChanged();
    update();
}

qreal PixelHeartItem::flash() const {
    return m_flash;
}

void PixelHeartItem::setFlash(qreal flash) {
    if (qFuzzyCompare(1.0 + m_flash, 1.0 + flash)) {
        return;
    }
    m_flash = flash;
    emit colorChanged();
    update();
}

QList<QColor> PixelHeartItem::shadesOf(const QColor& chosen) {
    // A colour as light as it goes leaves the highlight nowhere to be
    // lighter, and a white heart is then a flat white shape. The body is
    // taken down a little instead, so the highlight still shows.
    const QColor body = chosen.valueF() > 0.9 ? shifted(chosen, 0.86, 1.0, 0.0) : chosen;

    const QColor outline = shifted(body, 0.38, 1.1, -0.02);
    const QColor shadow = shifted(body, 0.7, 1.05, -0.01);

    // Towards white, keeping a little of the colour.
    const QColor highlight = QColor::fromRgbF(
        static_cast<float>(body.redF() + (1.0 - body.redF()) * 0.7),
        static_cast<float>(body.greenF() + (1.0 - body.greenF()) * 0.7),
        static_cast<float>(body.blueF() + (1.0 - body.blueF()) * 0.7),
        body.alphaF());

    return {outline, body, shadow, highlight};
}

QSGNode* PixelHeartItem::updatePaintNode(QSGNode* old, UpdatePaintNodeData* /*data*/) {
    auto* node = static_cast<QSGGeometryNode*>(old);

    const int count = static_cast<int>(m_squares.size()) / kNumbersPerSquare;
    if (count == 0 || m_pixelSize <= 0.0) {
        delete node;
        return nullptr;
    }

    if (node == nullptr) {
        node = new QSGGeometryNode;
        auto* geometry =
            new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setFlag(QSGNode::OwnsMaterial);
    }

    QSGGeometry* geometry = node->geometry();
    if (geometry->vertexCount() != count * 6) {
        geometry->allocate(count * 6);
    }

    QList<QColor> shades = shadesOf(m_color);

    // On a kick the outline lights up towards the highlight and fades.
    if (m_flash > 0.0) {
        const qreal f = std::clamp<qreal>(m_flash, 0.0, 1.0) * 0.85;
        const QColor& from = shades.at(0);
        const QColor& to = shades.at(3);
        shades[0] = QColor::fromRgbF(static_cast<float>(from.redF() + (to.redF() - from.redF()) * f),
                                     static_cast<float>(from.greenF() + (to.greenF() - from.greenF()) * f),
                                     static_cast<float>(from.blueF() + (to.blueF() - from.blueF()) * f),
                                     from.alphaF());
    }

    // On whole screen pixels, as the screen's own pixels are: the device
    // pixel ratio is the window's, and what is a whole pixel here is a
    // whole pixel there when it is a whole number, which it nearly always
    // is on a desktop.
    const auto snapped = [](qreal at) { return std::round(at); };

    auto* v = geometry->vertexDataAsColoredPoint2D();

    for (int n = 0; n < count; ++n) {
        const qsizetype at = static_cast<qsizetype>(n) * kNumbersPerSquare;
        const qreal x = m_squares.at(at);
        const qreal y = m_squares.at(at + 1);
        const qreal side = m_squares.at(at + 2);
        const int shade = std::clamp(static_cast<int>(m_squares.at(at + 3)), 0, 3);
        const qreal there = std::clamp<qreal>(m_squares.at(at + 4), 0.0, 1.0);

        // Each edge snapped on its own, so two pixels side by side share
        // the screen pixel between them exactly: rounded as a corner and a
        // width, the rounding of one and the other left a hairline between.
        const qreal half = side * m_pixelSize / 2.0;
        const qreal cx = m_middle.x() + x * m_pixelSize;
        const qreal cy = m_middle.y() + y * m_pixelSize;
        const qreal left = snapped(cx - half);
        const qreal top = snapped(cy - half);
        const auto right = static_cast<float>(std::max(left + 1.0, snapped(cx + half)));
        const auto bottom = static_cast<float>(std::max(top + 1.0, snapped(cy + half)));

        const QColor& c = shades.at(shade);
        const qreal alpha = c.alphaF() * there;

        // Premultiplied, which is what the scene graph blends.
        const auto r = static_cast<uchar>(std::lround(c.redF() * alpha * 255.0));
        const auto g = static_cast<uchar>(std::lround(c.greenF() * alpha * 255.0));
        const auto b = static_cast<uchar>(std::lround(c.blueF() * alpha * 255.0));
        const auto a = static_cast<uchar>(std::lround(alpha * 255.0));

        const auto l = static_cast<float>(left);
        const auto t = static_cast<float>(top);

        QSGGeometry::ColoredPoint2D* corner = v + static_cast<qsizetype>(n) * 6;
        corner[0].set(l, t, r, g, b, a);
        corner[1].set(right, t, r, g, b, a);
        corner[2].set(l, bottom, r, g, b, a);
        corner[3].set(right, t, r, g, b, a);
        corner[4].set(right, bottom, r, g, b, a);
        corner[5].set(l, bottom, r, g, b, a);
    }

    node->markDirty(QSGNode::DirtyGeometry | QSGNode::DirtyMaterial);
    return node;
}

}  // namespace lw::view
