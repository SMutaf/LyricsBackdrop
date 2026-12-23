#include "view/spectrum_glass_item.h"

#include "view/renderer_support.h"
#include "view/spectrum_item.h"
#include "view/spectrum_light_item.h"

#include <QMatrix4x4>
#include <QQuickWindow>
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

// The screen the sizes in the shader are given for.
constexpr qreal kMeasuredOn = 1080.0;

// How tall a bar with nothing to say stands: a bead of glass, as tall as it
// is wide until it is wide enough to be a slab.
constexpr qreal kMostResting = 26.0;

// Room round a bar for its shadow, and round the light for its falloff, in
// the pixels of that screen.
constexpr qreal kShadowRoom = 26.0;
constexpr qreal kLightReach = 156.0;

struct GlassVertex {
    float x;
    float y;
    uchar red;
    uchar green;
    uchar blue;
    uchar alpha;
    float across;
    float up;
    float halfWide;
    float tall;
    float level;
    float along;
};

const QSGGeometry::AttributeSet& glassAttributes() {
    static QSGGeometry::Attribute attributes[] = {
        QSGGeometry::Attribute::createWithAttributeType(
            0, 2, QSGGeometry::FloatType, QSGGeometry::PositionAttribute),
        QSGGeometry::Attribute::createWithAttributeType(
            1, 4, QSGGeometry::UnsignedByteType, QSGGeometry::ColorAttribute),
        QSGGeometry::Attribute::createWithAttributeType(
            2, 2, QSGGeometry::FloatType, QSGGeometry::UnknownAttribute),
        QSGGeometry::Attribute::createWithAttributeType(
            3, 4, QSGGeometry::FloatType, QSGGeometry::UnknownAttribute),
    };

    static QSGGeometry::AttributeSet set = {4, sizeof(GlassVertex), attributes};
    return set;
}

class GlassMaterial final : public QSGMaterial {
public:
    // kick, since, hat, seconds, heard, glow, wall, tallest and perPixel, in
    // the order the shaders declare them.
    std::array<float, 9> numbers{};

    GlassMaterial() {
        setFlag(Blending, true);
    }

    [[nodiscard]] QSGMaterialType* type() const override {
        static QSGMaterialType kind;
        return &kind;
    }

    [[nodiscard]] QSGMaterialShader* createShader(QSGRendererInterface::RenderMode mode) const override;

    [[nodiscard]] int compare(const QSGMaterial* other) const override {
        const auto& theirs = static_cast<const GlassMaterial*>(other)->numbers;
        return numbers < theirs ? -1 : theirs < numbers ? 1 : 0;
    }
};

class GlassShader final : public QSGMaterialShader {
public:
    GlassShader() {
        setShaderFileName(VertexStage, QStringLiteral(":/lw/view/glass_bar.vert.qsb"));
        setShaderFileName(FragmentStage, QStringLiteral(":/lw/view/glass_bar.frag.qsb"));
    }

    bool updateUniformData(RenderState& state, QSGMaterial* newMaterial, QSGMaterial* /*old*/) override {
        char* block = state.uniformData()->data();

        if (state.isMatrixDirty()) {
            const QMatrix4x4 matrix = state.combinedMatrix();
            std::memcpy(block, matrix.constData(), 64);
        }
        if (state.isOpacityDirty()) {
            const float opacity = state.opacity();
            std::memcpy(block + 64, &opacity, sizeof(float));
        }

        const auto& numbers = static_cast<const GlassMaterial*>(newMaterial)->numbers;
        std::memcpy(block + 68, numbers.data(), sizeof(numbers));
        return true;
    }
};

QSGMaterialShader* GlassMaterial::createShader(QSGRendererInterface::RenderMode /*mode*/) const {
    return new GlassShader;
}

}  // namespace

SpectrumGlassItem::SpectrumGlassItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
}

QList<qreal> SpectrumGlassItem::levels() const { return m_levels; }
void SpectrumGlassItem::setLevels(const QList<qreal>& levels) {
    m_levels = levels;
    emit levelsChanged();
    update();
}

#define LW_GLASS_SETTER(Type, Given, name, setter, member, told)                                  \
    Type SpectrumGlassItem::name() const { return member; }                                       \
    void SpectrumGlassItem::setter(Given value) {                                                 \
        if (member == value) {                                                                    \
            return;                                                                               \
        }                                                                                         \
        member = value;                                                                           \
        emit told();                                                                              \
        update();                                                                                 \
    }

LW_GLASS_SETTER(QVector4D, const QVector4D&, drums, setDrums, m_drums, levelsChanged)
LW_GLASS_SETTER(qreal, qreal, gapRatio, setGapRatio, m_gapRatio, lookChanged)
LW_GLASS_SETTER(QColor, const QColor&, color, setColor, m_color, lookChanged)
LW_GLASS_SETTER(QColor, const QColor&, colorTo, setColorTo, m_colorTo, lookChanged)
LW_GLASS_SETTER(qreal, qreal, glow, setGlow, m_glow, lookChanged)
LW_GLASS_SETTER(qreal, qreal, wallLight, setWallLight, m_wallLight, lookChanged)
LW_GLASS_SETTER(qreal, qreal, screenHeight, setScreenHeight, m_screenHeight, lookChanged)

#undef LW_GLASS_SETTER

QSGNode* SpectrumGlassItem::updatePaintNode(QSGNode* old, UpdatePaintNodeData* /*data*/) {
    auto* node = static_cast<QSGGeometryNode*>(old);

    const int bars = static_cast<int>(m_levels.size());
    if (bars <= 0 || width() <= 1.0 || height() <= 1.0 || !rendererRunsOurShaders(this)) {
        delete node;
        return nullptr;
    }

    // Everything the shader is told is in the pixels of the screen its sizes
    // were chosen on; only where a corner is drawn is in this one's.
    const qreal unit = std::max<qreal>(0.05, m_screenHeight / kMeasuredOn);
    const qreal tallest = height() / unit;

    const BarLayout laid = barLayout(width(), bars, m_gapRatio);
    const qreal pitch = width() / bars / unit;
    const qreal half = std::max<qreal>(0.5, laid.barAcross / unit * 0.5);
    const qreal resting = std::min({kMostResting, pitch * 0.86, tallest});

    const auto tallOf = [&](qreal level) { return resting + level * (tallest - resting); };
    const auto alongOf = [&](qreal bar) { return bars > 1 ? bar / (bars - 1) : 0.0; };

    const int together = (bars + kMostLights - 1) / kMostLights;
    const int lights = (bars + together - 1) / together;

    if (node == nullptr) {
        node = new QSGGeometryNode;
        auto* geometry = new QSGGeometry(glassAttributes(), 0);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry);
        node->setMaterial(new GlassMaterial);
        node->setFlag(QSGNode::OwnsMaterial);
    }

    constexpr int kCorners = 6;
    QSGGeometry* geometry = node->geometry();
    const int count = (bars + lights) * kCorners;
    if (geometry->vertexCount() != count) {
        geometry->allocate(count);
    }
    auto* vertex = static_cast<GlassVertex*>(geometry->vertexData());

    // One quad about `middle`, across the row in this item's pixels, with
    // the rest in the shader's.
    const auto quad = [&](qreal middle, qreal reach, qreal top, qreal halfWide, qreal tall, qreal level, qreal along) {
        const QColor c = lightBetween(m_color, m_colorTo, along);
        const auto corner = [&](qreal across, qreal up) {
            *vertex++ = {static_cast<float>(middle + across * unit),
                         static_cast<float>(height() - up * unit),
                         static_cast<uchar>(c.red()),
                         static_cast<uchar>(c.green()),
                         static_cast<uchar>(c.blue()),
                         255,
                         static_cast<float>(across),
                         static_cast<float>(up),
                         static_cast<float>(halfWide),
                         static_cast<float>(tall),
                         static_cast<float>(level),
                         static_cast<float>(along)};
        };
        corner(-reach, 0.0);
        corner(reach, 0.0);
        corner(-reach, top);
        corner(reach, 0.0);
        corner(reach, top);
        corner(-reach, top);
    };

    // The light first, all of it, so that no bar is lit by the one after it.
    qreal heard = 0.0;
    for (int light = 0; light < lights; ++light) {
        const int from = light * together;
        const int to = std::min(bars, from + together);
        qreal level = 0.0;
        for (int bar = from; bar < to; ++bar) {
            level += std::clamp<qreal>(m_levels.at(bar), 0.0, 1.0);
        }
        heard += level;
        level /= to - from;

        const qreal middle = (laid.middleOf(from) + laid.middleOf(to - 1)) * 0.5;
        const qreal tall = tallOf(level);
        const qreal reach = level > 0.02 ? kLightReach : 0.0;
        quad(middle, reach, tall + reach, -pitch * (to - from), tall, level, alongOf((from + to - 1) * 0.5));
    }

    for (int bar = 0; bar < bars; ++bar) {
        const qreal level = std::clamp<qreal>(m_levels.at(bar), 0.0, 1.0);
        const qreal tall = tallOf(level);
        quad(laid.middleOf(bar), half + kShadowRoom, tall + kShadowRoom, half, tall, level, alongOf(bar));
    }

    const qreal dpr = window() != nullptr ? window()->effectiveDevicePixelRatio() : 1.0;
    static_cast<GlassMaterial*>(node->material())->numbers = {
        std::clamp(m_drums.x(), 0.0F, 1.0F),
        std::max(m_drums.y(), 0.0F),
        std::clamp(m_drums.z(), 0.0F, 1.0F),
        m_drums.w(),
        static_cast<float>(std::clamp<qreal>(heard / bars * 1.6, 0.0, 1.0)),
        static_cast<float>(std::clamp<qreal>(m_glow, 0.0, 1.0)),
        // Dark enough or light enough to be called one or the other, and
        // between the two a little of both.
        static_cast<float>(std::clamp<qreal>((m_wallLight - 0.42) / 0.30, 0.0, 1.0)),
        static_cast<float>(tallest),
        static_cast<float>(1.0 / (unit * dpr)),
    };

    node->markDirty(QSGNode::DirtyGeometry | QSGNode::DirtyMaterial);
    return node;
}

}  // namespace lw::view
