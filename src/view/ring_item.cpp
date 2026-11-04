#include "view/ring_item.h"

#include "view/renderer_support.h"
#include "view/scene_materials.h"

#include <QRandomGenerator>
#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGNode>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::view {
namespace {

constexpr int kVerticesPerParticle = 6;

// The corners of one particle's quad, as two triangles.
constexpr qreal kCorners[kVerticesPerParticle][2] = {
    {-1.0, -1.0}, {1.0, -1.0}, {-1.0, 1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}};

// Where the particles sit round the ring.
//
// Not evenly: a ring of particles spaced exactly alike reads as a dotted
// line however much it is displaced afterwards, because the eye finds the
// spacing. So each one is given a place of its own, settled once, and the
// ring is the same ring every time it is laid out.
//
// The generator is seeded rather than taken from the machine, so that a ring
// looks the same on two screens and the same in a picture of it twice.
[[nodiscard]] QRandomGenerator settledRandom() {
    return QRandomGenerator(0x5eed1e55U);
}

}  // namespace

RingItem::RingItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
}

int RingItem::count() const {
    return m_count;
}

void RingItem::setCount(int count) {
    const int wanted = std::clamp(count, 0, kMostParticles);
    if (m_count == wanted) {
        return;
    }

    m_count = wanted;
    emit shapeChanged();
    update();
}

qreal RingItem::radius() const {
    return m_radius;
}

void RingItem::setRadius(qreal radius) {
    if (qFuzzyCompare(m_radius, radius)) {
        return;
    }

    m_radius = radius;
    emit shapeChanged();
    update();
}

qreal RingItem::band() const {
    return m_band;
}

void RingItem::setBand(qreal band) {
    if (qFuzzyCompare(m_band, band)) {
        return;
    }

    m_band = band;
    emit shapeChanged();
    update();
}

qreal RingItem::swell() const {
    return m_swell;
}

void RingItem::setSwell(qreal swell) {
    if (qFuzzyCompare(m_swell, swell)) {
        return;
    }

    m_swell = swell;
    emit movedChanged();
    update();
}

qreal RingItem::spread() const {
    return m_spread;
}

void RingItem::setSpread(qreal spread) {
    if (qFuzzyCompare(m_spread, spread)) {
        return;
    }

    m_spread = spread;
    emit movedChanged();
    update();
}

qreal RingItem::drift() const {
    return m_drift;
}

void RingItem::setDrift(qreal drift) {
    if (qFuzzyCompare(m_drift, drift)) {
        return;
    }

    m_drift = drift;
    emit movedChanged();
    update();
}

qreal RingItem::wander() const {
    return m_wander;
}

void RingItem::setWander(qreal wander) {
    if (qFuzzyCompare(m_wander, wander)) {
        return;
    }

    m_wander = wander;
    emit movedChanged();
    update();
}

qreal RingItem::grain() const {
    return m_grain;
}

void RingItem::setGrain(qreal grain) {
    if (qFuzzyCompare(m_grain, grain)) {
        return;
    }

    m_grain = grain;
    emit movedChanged();
    update();
}

qreal RingItem::brightness() const {
    return m_brightness;
}

void RingItem::setBrightness(qreal brightness) {
    if (qFuzzyCompare(m_brightness, brightness)) {
        return;
    }

    m_brightness = brightness;
    emit movedChanged();
    update();
}

QColor RingItem::color() const {
    return m_color;
}

void RingItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }

    m_color = color;
    emit movedChanged();
    update();
}

QColor RingItem::colorTo() const {
    return m_colorTo;
}

void RingItem::setColorTo(const QColor& color) {
    if (m_colorTo == color) {
        return;
    }

    m_colorTo = color;
    emit movedChanged();
    update();
}

bool RingItem::gradient() const {
    return m_gradient;
}

void RingItem::setGradient(bool gradient) {
    if (m_gradient == gradient) {
        return;
    }

    m_gradient = gradient;
    emit movedChanged();
    update();
}

bool RingItem::drawable() const {
    return m_drawable;
}

void RingItem::itemChange(ItemChange change, const ItemChangeData& data) {
    QQuickItem::itemChange(change, data);

    if (change != ItemSceneChange) {
        return;
    }

    // The answer only exists once the item is in a window, and whoever puts
    // it on screen is waiting for it to decide whether to draw the quiet
    // ring instead.
    const bool able = rendererRunsOurShaders(this);
    if (able == m_drawable) {
        return;
    }

    m_drawable = able;
    emit drawableChanged();
    update();
}

QSGNode* RingItem::updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) {
    Q_UNUSED(data)

    const qreal wide = width();
    const qreal tall = height();

    // A machine that cannot run the shader draws nothing here. It is not a
    // half-drawn ring: whoever put this on screen draws the quiet one
    // instead, and two rings at once would be worse than either.
    if (!rendererRunsOurShaders(this) || m_count <= 0 || wide <= 1.0 || tall <= 1.0) {
        delete old;

        m_writtenFor = 0;
        return nullptr;
    }

    auto* node = static_cast<QSGGeometryNode*>(old);
    if (node == nullptr) {
        node = new QSGGeometryNode;

        node->setMaterial(new RingMaterial);
        node->setFlag(QSGNode::OwnsMaterial);

        m_writtenFor = 0;
    }

    // Measured across the smaller side, so a ring is a ring on any shape of
    // item rather than an ellipse on a wide one.
    const qreal side = std::min(wide, tall);
    const qreal radiusPx = m_radius * side;
    const qreal bandPx = m_band * side;

    const int wanted = m_count * kVerticesPerParticle;

    auto* geometry = node->geometry();
    const bool sameShape = m_writtenFor == m_count && qFuzzyCompare(m_writtenWide, wide) &&
                           qFuzzyCompare(m_writtenTall, tall) &&
                           qFuzzyCompare(m_writtenRadius, radiusPx) &&
                           qFuzzyCompare(m_writtenBand, bandPx);

    if (geometry == nullptr || geometry->vertexCount() != wanted) {
        geometry = new QSGGeometry(ringAttributes(), wanted);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry);

        m_writtenFor = 0;
    }

    // The one expensive thing here, and it is done when the ring changes
    // shape rather than when the music does. Everything the music changes
    // is a number the shader is handed.
    if (!sameShape || m_writtenFor != m_count) {
        auto* vertices = static_cast<RingVertex*>(geometry->vertexData());
        QRandomGenerator random = settledRandom();

        const qreal middleX = wide / 2.0;
        const qreal middleY = tall / 2.0;

        for (int particle = 0; particle < m_count; ++particle) {
            const qreal turn = random.generateDouble();
            const qreal across = random.generateDouble() * 2.0 - 1.0;
            const qreal phase = random.generateDouble() * 64.0;
            const qreal size = random.generateDouble();

            // Thicker towards the middle of the band than at its edges: a
            // band of smoke is not a band of evenly spread dots.
            const qreal leaning = across * std::abs(across);

            const qreal angle = turn * 2.0 * std::numbers::pi;
            const qreal out = radiusPx + bandPx * leaning;

            const qreal atX = middleX + std::cos(angle) * out;
            const qreal atY = middleY + std::sin(angle) * out;

            const int at = particle * kVerticesPerParticle;
            for (int corner = 0; corner < kVerticesPerParticle; ++corner) {
                vertices[at + corner].set(
                    atX, atY, turn, leaning, phase, size, kCorners[corner][0], kCorners[corner][1]);
            }
        }

        m_writtenFor = m_count;
        m_writtenWide = wide;
        m_writtenTall = tall;
        m_writtenRadius = radiusPx;
        m_writtenBand = bandPx;

        node->markDirty(QSGNode::DirtyGeometry);
    }

    auto* material = static_cast<RingMaterial*>(node->material());

    material->radius = static_cast<float>(radiusPx);
    material->band = static_cast<float>(bandPx);
    material->centreX = static_cast<float>(wide / 2.0);
    material->centreY = static_cast<float>(tall / 2.0);

    material->swell = static_cast<float>(m_swell);
    material->spread = static_cast<float>(m_spread);
    material->drift = static_cast<float>(m_drift);

    material->wander = static_cast<float>(m_wander);
    material->grain = static_cast<float>(std::max<qreal>(0.5, m_grain));
    material->brightness = static_cast<float>(m_brightness);

    material->red = static_cast<float>(m_color.redF());
    material->green = static_cast<float>(m_color.greenF());
    material->blue = static_cast<float>(m_color.blueF());
    material->alpha = static_cast<float>(m_color.alphaF());

    material->redTo = static_cast<float>(m_colorTo.redF());
    material->greenTo = static_cast<float>(m_colorTo.greenF());
    material->blueTo = static_cast<float>(m_colorTo.blueF());
    material->alphaTo = static_cast<float>(m_colorTo.alphaF());

    material->gradient = m_gradient ? 1.0F : 0.0F;

    node->markDirty(QSGNode::DirtyMaterial);
    return node;
}

}  // namespace lw::view
