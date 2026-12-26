#include "view/flat_shapes.h"

#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace lw::view {
namespace {

[[nodiscard]] uchar byteOf(qreal value) {
    return static_cast<uchar>(std::clamp(value, 0.0, 1.0) * 255.0 + 0.5);
}

}  // namespace

Tint blended(const Tint& from, const Tint& to, qreal share) {
    const auto k = static_cast<float>(share);
    return {from.red + (to.red - from.red) * k, from.green + (to.green - from.green) * k,
            from.blue + (to.blue - from.blue) * k};
}

void FlatShapes::start(qreal pixel) {
    m_corners.clear();
    m_order.clear();
    m_pixel = std::max(0.01, pixel);
}

quint32 FlatShapes::corner(qreal x, qreal y, const Tint& colour, qreal alpha) {
    QSGGeometry::ColoredPoint2D point;
    point.set(static_cast<float>(x), static_cast<float>(y), byteOf(colour.red * alpha),
              byteOf(colour.green * alpha), byteOf(colour.blue * alpha), byteOf(alpha));
    m_corners.push_back(point);
    return static_cast<quint32>(m_corners.size() - 1);
}

void FlatShapes::triangle(quint32 a, quint32 b, quint32 c) {
    m_order.push_back(a);
    m_order.push_back(b);
    m_order.push_back(c);
}

void FlatShapes::band(const std::vector<Rib>& ribs) {
    const std::size_t many = ribs.size();
    if (many < 2) {
        return;
    }

    // Four corners to a rib: nothing, all of it, all of it, nothing.
    std::array<quint32, 4> before{};
    for (std::size_t i = 0; i < many; ++i) {
        const Spot& a = ribs[i > 0 ? i - 1 : 0].at;
        const Spot& b = ribs[std::min(many - 1, i + 1)].at;
        const qreal far = std::hypot(b.x - a.x, b.y - a.y);
        const qreal over = far > 0.0 ? 1.0 / far : 1.0;
        const Spot aside{-(b.y - a.y) * over, (b.x - a.x) * over};

        const Rib& rib = ribs[i];
        const qreal half = m_pixel * 0.5;
        const qreal alpha = rib.alpha * std::clamp(rib.wide / half, 0.0, 1.0);
        const qreal wide = std::max(rib.wide, half);

        std::array<quint32, 4> now{};
        const std::array<qreal, 4> out = {-(wide + half), -(wide - half), wide - half, wide + half};
        for (std::size_t k = 0; k < 4; ++k) {
            now[k] = corner(rib.at.x + aside.x * out[k], rib.at.y + aside.y * out[k], rib.colour,
                            k == 1 || k == 2 ? alpha : 0.0);
        }
        if (i > 0) {
            for (std::size_t k = 0; k < 3; ++k) {
                triangle(before[k], before[k + 1], now[k]);
                triangle(now[k], before[k + 1], now[k + 1]);
            }
        }
        before = now;
    }
}

void FlatShapes::speck(const Spot& middle,
                       const Spot& way,
                       qreal along,
                       qreal wide,
                       const Tint& colour,
                       qreal alpha) {
    constexpr int kSides = 8;
    const quint32 centre = corner(middle.x, middle.y, colour, alpha);
    std::array<quint32, kSides> inner{};
    std::array<quint32, kSides> outer{};
    for (std::size_t i = 0; i < kSides; ++i) {
        const qreal round = 6.283185307 * static_cast<qreal>(i) / kSides;
        const qreal on = std::cos(round) * along;
        const qreal aside = std::sin(round) * wide;
        const Spot to{way.x * on - way.y * aside, way.y * on + way.x * aside};
        inner[i] = corner(middle.x + to.x * 0.5, middle.y + to.y * 0.5, colour, alpha * 0.8);
        outer[i] = corner(middle.x + to.x, middle.y + to.y, colour, 0.0);
    }
    for (std::size_t i = 0; i < kSides; ++i) {
        const std::size_t next = (i + 1) % kSides;
        triangle(centre, inner[i], inner[next]);
        triangle(inner[i], outer[i], inner[next]);
        triangle(inner[next], outer[i], outer[next]);
    }
}

void FlatShapes::castShadow(const Spot& by, qreal dark) {
    const std::size_t corners = m_corners.size();
    const std::size_t order = m_order.size();
    std::vector<QSGGeometry::ColoredPoint2D> all;
    all.reserve(corners * 2);
    for (const QSGGeometry::ColoredPoint2D& point : m_corners) {
        QSGGeometry::ColoredPoint2D moved;
        moved.set(point.x + static_cast<float>(by.x), point.y + static_cast<float>(by.y), 0, 0, 0,
                  byteOf(point.a / 255.0 * dark));
        all.push_back(moved);
    }
    all.insert(all.end(), m_corners.begin(), m_corners.end());
    m_corners = std::move(all);

    m_order.reserve(order * 2);
    for (std::size_t i = 0; i < order; ++i) {
        m_order.push_back(m_order[i] + static_cast<quint32>(corners));
    }
}

bool FlatShapes::isEmpty() const {
    return m_order.empty();
}

int FlatShapes::corners() const {
    return static_cast<int>(m_corners.size());
}

QSGNode* FlatShapes::into(QSGNode* old) const {
    auto* node = static_cast<QSGGeometryNode*>(old);
    if (isEmpty()) {
        delete node;
        return nullptr;
    }

    if (node == nullptr) {
        node = new QSGGeometryNode;
        auto* geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0, 0,
                                         QSGGeometry::UnsignedIntType);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setFlag(QSGNode::OwnsMaterial);
    }

    QSGGeometry* geometry = node->geometry();
    const int corners = static_cast<int>(m_corners.size());
    const int order = static_cast<int>(m_order.size());
    if (geometry->vertexCount() != corners || geometry->indexCount() != order) {
        geometry->allocate(corners, order);
    }
    std::memcpy(geometry->vertexData(), m_corners.data(), m_corners.size() * sizeof(m_corners[0]));
    std::memcpy(geometry->indexDataAsUInt(), m_order.data(), m_order.size() * sizeof(quint32));
    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}

}  // namespace lw::view
