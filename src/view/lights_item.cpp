#include "view/lights_item.h"

#include "view/renderer_support.h"

#include <QByteArray>
#include <QMatrix4x4>
#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGMaterial>
#include <QSGMaterialShader>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace lw::view {
namespace {

// Where the heads all point on a drop, as shares of the item: the middle of
// the screen, which is where a stage would be, and above where words usually
// sit, so the brightest moment of the song is not laid over them.
constexpr qreal kGatherAtX = 0.5;
constexpr qreal kGatherAtY = 0.5;

// How far apart they are thrown after it, in radians at the very ends of the
// rig, before the engine says how far through that it is.
constexpr qreal kFanReach = 0.55;

// Where each number sits in the block the shaders read. It has to match the
// block declared in lights.vert and lights.frag to the byte, under std140:
// floats on fours, pairs on eights, and everything four wide on sixteens.
constexpr int kMatrixAt = 0;
constexpr int kOpacityAt = 64;
constexpr int kCountAt = 68;
constexpr int kWidthAt = 72;
constexpr int kHazeAt = 76;
constexpr int kSizeAt = 80;
constexpr int kHazeTravelledAt = 88;
constexpr int kFlashAt = 92;
constexpr int kWashAt = 96;
constexpr int kSpotAt = 112;
constexpr int kSpotColourAt = 128;
constexpr int kCapAt = 144;
constexpr int kPlacesAt = 160;
constexpr int kLightsAt = kPlacesAt + 16 * LightsItem::kMostBeams;

// What the shader is handed, worked out on the item's side and copied over
// on the render side.
struct Rig {
    float count = 0.0F;
    float width = 0.06F;
    float haze = 0.6F;
    float wide = 1.0F;
    float tall = 1.0F;
    float travelled = 0.0F;
    float flash = 0.0F;
    std::array<float, 4> wash{};
    std::array<float, 4> spot{};
    std::array<float, 4> spotColour{};
    float cap = 0.55F;

    // Per head: where it hangs and which way it points, and its light.
    std::array<std::array<float, 4>, LightsItem::kMostBeams> places{};
    std::array<std::array<float, 4>, LightsItem::kMostBeams> lights{};
};

void writeFloats(char* block, int at, const float* values, int count) {
    std::memcpy(block + at, values, sizeof(float) * static_cast<size_t>(count));
}

class LightsMaterial;

class LightsShader final : public QSGMaterialShader {
public:
    LightsShader() {
        setShaderFileName(VertexStage, QStringLiteral(":/lw/view/lights.vert.qsb"));
        setShaderFileName(FragmentStage, QStringLiteral(":/lw/view/lights.frag.qsb"));
    }

    bool updateUniformData(RenderState& state,
                           QSGMaterial* newMaterial,
                           QSGMaterial* oldMaterial) override;
};

class LightsMaterial final : public QSGMaterial {
public:
    LightsMaterial() {
        setFlag(Blending, true);
    }

    [[nodiscard]] QSGMaterialType* type() const override {
        static QSGMaterialType kind;
        return &kind;
    }

    [[nodiscard]] QSGMaterialShader* createShader(
        QSGRendererInterface::RenderMode mode) const override {
        Q_UNUSED(mode)
        return new LightsShader;
    }

    // There is one of these on screen, and nothing to batch it with: two
    // are the same only if they are the same one.
    [[nodiscard]] int compare(const QSGMaterial* other) const override {
        if (this == other) {
            return 0;
        }

        return this < other ? -1 : 1;
    }

    Rig rig;
};

bool LightsShader::updateUniformData(RenderState& state,
                                     QSGMaterial* newMaterial,
                                     QSGMaterial* oldMaterial) {
    Q_UNUSED(oldMaterial)

    char* block = state.uniformData()->data();

    if (state.isMatrixDirty()) {
        const QMatrix4x4 matrix = state.combinedMatrix();
        std::memcpy(block + kMatrixAt, matrix.constData(), 64);
    }

    if (state.isOpacityDirty()) {
        const float opacity = static_cast<float>(state.opacity());
        std::memcpy(block + kOpacityAt, &opacity, sizeof(float));
    }

    // All of it, every frame: a few hundred bytes, and nearly all of them
    // change whenever anything does.
    const Rig& rig = static_cast<const LightsMaterial*>(newMaterial)->rig;

    writeFloats(block, kCountAt, &rig.count, 1);
    writeFloats(block, kWidthAt, &rig.width, 1);
    writeFloats(block, kHazeAt, &rig.haze, 1);

    const float size[2] = {rig.wide, rig.tall};
    writeFloats(block, kSizeAt, size, 2);

    writeFloats(block, kHazeTravelledAt, &rig.travelled, 1);
    writeFloats(block, kFlashAt, &rig.flash, 1);
    writeFloats(block, kWashAt, rig.wash.data(), 4);
    writeFloats(block, kSpotAt, rig.spot.data(), 4);
    writeFloats(block, kSpotColourAt, rig.spotColour.data(), 4);
    writeFloats(block, kCapAt, &rig.cap, 1);

    for (int beam = 0; beam < LightsItem::kMostBeams; ++beam) {
        writeFloats(block, kPlacesAt + 16 * beam, rig.places[static_cast<size_t>(beam)].data(), 4);
        writeFloats(block, kLightsAt + 16 * beam, rig.lights[static_cast<size_t>(beam)].data(), 4);
    }

    return true;
}

}  // namespace

LightsItem::LightsItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
}

void LightsItem::changed() {
    emit lookChanged();
    update();
}

QList<qreal> LightsItem::beams() const {
    return m_beams;
}

void LightsItem::setBeams(const QList<qreal>& beams) {
    if (m_beams == beams) {
        return;
    }

    m_beams = beams;
    changed();
}

qreal LightsItem::beamWidth() const {
    return m_beamWidth;
}

void LightsItem::setBeamWidth(qreal width) {
    if (qFuzzyCompare(m_beamWidth, width)) {
        return;
    }

    m_beamWidth = width;
    changed();
}

qreal LightsItem::gather() const {
    return m_gather;
}

void LightsItem::setGather(qreal gather) {
    if (qFuzzyCompare(m_gather, gather)) {
        return;
    }

    m_gather = gather;
    changed();
}

qreal LightsItem::haze() const {
    return m_haze;
}

void LightsItem::setHaze(qreal haze) {
    if (qFuzzyCompare(m_haze, haze)) {
        return;
    }

    m_haze = haze;
    changed();
}

qreal LightsItem::hazeTravelled() const {
    return m_hazeTravelled;
}

void LightsItem::setHazeTravelled(qreal travelled) {
    if (qFuzzyCompare(m_hazeTravelled, travelled)) {
        return;
    }

    m_hazeTravelled = travelled;
    changed();
}

qreal LightsItem::wash() const {
    return m_wash;
}

void LightsItem::setWash(qreal wash) {
    if (qFuzzyCompare(m_wash, wash)) {
        return;
    }

    m_wash = wash;
    changed();
}

QColor LightsItem::washColor() const {
    return m_washColor;
}

void LightsItem::setWashColor(const QColor& color) {
    if (m_washColor == color) {
        return;
    }

    m_washColor = color;
    changed();
}

qreal LightsItem::spot() const {
    return m_spot;
}

void LightsItem::setSpot(qreal spot) {
    if (qFuzzyCompare(m_spot, spot)) {
        return;
    }

    m_spot = spot;
    changed();
}

QColor LightsItem::spotColor() const {
    return m_spotColor;
}

void LightsItem::setSpotColor(const QColor& color) {
    if (m_spotColor == color) {
        return;
    }

    m_spotColor = color;
    changed();
}

QRectF LightsItem::spotBox() const {
    return m_spotBox;
}

void LightsItem::setSpotBox(const QRectF& box) {
    if (m_spotBox == box) {
        return;
    }

    m_spotBox = box;
    changed();
}

qreal LightsItem::flash() const {
    return m_flash;
}

void LightsItem::setFlash(qreal flash) {
    if (qFuzzyCompare(m_flash, flash)) {
        return;
    }

    m_flash = flash;
    changed();
}

qreal LightsItem::cap() const {
    return m_cap;
}

void LightsItem::setCap(qreal cap) {
    if (qFuzzyCompare(m_cap, cap)) {
        return;
    }

    m_cap = cap;
    changed();
}

bool LightsItem::drawable() const {
    return m_drawable;
}

int LightsItem::beamCount() const {
    return std::min<int>(kMostBeams, static_cast<int>(m_beams.size() / kNumbersPerBeam));
}

qreal LightsItem::drawnAim(int beam) const {
    if (beam < 0 || beam >= beamCount()) {
        return 0.0;
    }

    const qreal wide = std::max<qreal>(1.0, width());
    const qreal tall = std::max<qreal>(1.0, height());

    const int at = beam * kNumbersPerBeam;
    const qreal fromX = m_beams.at(at) * wide;
    const qreal fromY = m_beams.at(at + 1) * tall;
    const qreal aimed = m_beams.at(at + 2);

    if (m_gather > 0.0) {
        // In onto one point. The angle to it is worked out in pixels, so
        // that "one point" is one point on a wide screen as well as a
        // square one.
        const qreal toPoint = std::atan2(kGatherAtX * wide - fromX, kGatherAtY * tall - fromY);
        return aimed + (toPoint - aimed) * std::min<qreal>(1.0, m_gather);
    }

    // And thrown open: each head away from the middle by how far from the
    // middle it hangs, so the rig opens like a fan rather than tilting.
    const qreal side = std::clamp((m_beams.at(at) - 0.5) * 2.0, -1.0, 1.0);
    return aimed - m_gather * kFanReach * side;
}

void LightsItem::itemChange(ItemChange change, const ItemChangeData& data) {
    QQuickItem::itemChange(change, data);

    if (change != ItemSceneChange) {
        return;
    }

    // The answer only exists once the item is in a window, and whoever puts
    // it on screen is waiting for it to decide whether to draw the quiet
    // rig instead.
    const bool able = rendererRunsOurShaders(this);
    if (able == m_drawable) {
        return;
    }

    m_drawable = able;
    emit drawableChanged();
    update();
}

QSGNode* LightsItem::updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) {
    Q_UNUSED(data)

    const qreal wide = width();
    const qreal tall = height();
    const int count = beamCount();

    // Nothing drawn at all rather than something half right: a machine that
    // cannot run the shader has the quiet rig drawn instead, and an item
    // with no heads in it is an item that is not a rig.
    if (!rendererRunsOurShaders(this) || count <= 0 || wide <= 1.0 || tall <= 1.0) {
        delete old;
        return nullptr;
    }

    auto* node = static_cast<QSGGeometryNode*>(old);
    if (node == nullptr) {
        node = new QSGGeometryNode;

        auto* geometry = new QSGGeometry(QSGGeometry::defaultAttributes_TexturedPoint2D(), 4);
        geometry->setDrawingMode(QSGGeometry::DrawTriangleStrip);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry);

        node->setMaterial(new LightsMaterial);
        node->setFlag(QSGNode::OwnsMaterial);
    }

    // One quad over the whole item, with each corner carrying where it is
    // in the item's own pixels: that is all the shader needs to know which
    // pixel it is lighting.
    const QRectF whole(0.0, 0.0, wide, tall);
    QSGGeometry::updateTexturedRectGeometry(node->geometry(), whole, whole);
    node->markDirty(QSGNode::DirtyGeometry);

    Rig& rig = static_cast<LightsMaterial*>(node->material())->rig;

    rig.count = static_cast<float>(count);
    rig.width = static_cast<float>(std::clamp<qreal>(m_beamWidth, 0.005, 0.6));
    rig.haze = static_cast<float>(std::clamp<qreal>(m_haze, 0.0, 1.0));
    rig.wide = static_cast<float>(wide);
    rig.tall = static_cast<float>(tall);

    // Kept small before it is made a float, so the smoke does not start to
    // step after a desktop has been up for a week.
    rig.travelled = static_cast<float>(std::fmod(m_hazeTravelled, 1024.0));
    rig.flash = static_cast<float>(std::clamp<qreal>(m_flash, 0.0, 1.0));

    rig.wash = {static_cast<float>(m_washColor.redF()),
                static_cast<float>(m_washColor.greenF()),
                static_cast<float>(m_washColor.blueF()),
                static_cast<float>(std::max<qreal>(0.0, m_wash))};

    // The spot is an ellipse a little bigger than the box of words, so the
    // words sit inside the pool of light rather than on its edge. Never
    // smaller than a share of the screen, or a box with one short line in
    // it would get a pinpoint.
    const bool spotted = m_spot > 0.0 && m_spotBox.width() > 0.0 && m_spotBox.height() > 0.0;
    const QPointF middle = m_spotBox.center();
    rig.spot = {static_cast<float>(middle.x()),
                static_cast<float>(middle.y()),
                static_cast<float>(std::max(m_spotBox.width() * 0.62, wide * 0.14)),
                static_cast<float>(std::max(m_spotBox.height() * 0.9, tall * 0.1))};
    rig.spotColour = {static_cast<float>(m_spotColor.redF()),
                      static_cast<float>(m_spotColor.greenF()),
                      static_cast<float>(m_spotColor.blueF()),
                      spotted ? static_cast<float>(m_spot) : 0.0F};

    rig.cap = static_cast<float>(std::clamp<qreal>(m_cap, 0.05, 1.0));

    for (int beam = 0; beam < kMostBeams; ++beam) {
        auto& place = rig.places[static_cast<size_t>(beam)];
        auto& light = rig.lights[static_cast<size_t>(beam)];

        if (beam >= count) {
            place = {0.0F, 0.0F, 0.0F, 1.0F};
            light = {0.0F, 0.0F, 0.0F, 0.0F};
            continue;
        }

        const int at = beam * kNumbersPerBeam;
        const qreal aimed = drawnAim(beam);

        // Down the screen is down the item, so straight down is +y, and an
        // aim to the right is +x.
        place = {static_cast<float>(m_beams.at(at) * wide),
                 static_cast<float>(m_beams.at(at + 1) * tall),
                 static_cast<float>(std::sin(aimed)),
                 static_cast<float>(std::cos(aimed))};

        light = {static_cast<float>(m_beams.at(at + 4)),
                 static_cast<float>(m_beams.at(at + 5)),
                 static_cast<float>(m_beams.at(at + 6)),
                 static_cast<float>(std::max<qreal>(0.0, m_beams.at(at + 3)))};
    }

    node->markDirty(QSGNode::DirtyMaterial);
    return node;
}

}  // namespace lw::view
