#include "view/strings_item.h"

#include <QColor>
#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGNode>
#include <QSGVertexColorMaterial>
#include <QVariantMap>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::view {
namespace {

// How finely the curve is cut up. Every few pixels, so that no amount of
// swinging shows a corner, and no more than that, because a string is one
// smooth line and nothing is gained by cutting it finer than the screen.
constexpr qreal kPixelsPerSegment = 3.0;
constexpr int kFewestSegments = 24;
constexpr int kMostSegments = 640;

// How far out the glow reaches as a share of its width, and how strong it
// is at the line itself. Soft on purpose: the glow is light around a
// string, never a second line beside it.
constexpr qreal kGlowAtTheCore = 0.5;

// What a string carries, as the model handed it over.
struct Carried {
    QList<qreal> amplitudes;
    QList<qreal> phases;
    qreal energy = 0.0;
    QColor colour;
};

[[nodiscard]] QList<Carried> read(const QVariantList& given) {
    QList<Carried> strings;
    strings.reserve(given.size());

    for (const QVariant& entry : given) {
        const QVariantMap state = entry.toMap();

        Carried carried;
        for (const QVariant& amplitude : state.value(QStringLiteral("amplitudes")).toList()) {
            carried.amplitudes.append(amplitude.toReal());
        }
        for (const QVariant& phase : state.value(QStringLiteral("phases")).toList()) {
            carried.phases.append(phase.toReal());
        }

        carried.energy = state.value(QStringLiteral("energy")).toReal();
        carried.colour = state.value(QStringLiteral("color")).value<QColor>();

        strings.append(carried);
    }

    return strings;
}

// Where the string is at that point along it, in pixels across the item.
[[nodiscard]] qreal displacement(const Carried& string, qreal along, qreal swingPx) {
    qreal sum = 0.0;

    for (int harmonic = 1; harmonic <= string.amplitudes.size(); ++harmonic) {
        sum += string.amplitudes.at(harmonic - 1) * std::sin(harmonic * std::numbers::pi * along) *
               std::cos(string.phases.value(harmonic - 1));
    }

    return sum * swingPx;
}

// A ribbon along the curve: the middle at full colour, both edges at none.
// Drawn as triangles rather than a line, because a line of this width is
// mostly edge and a graphics card draws edges by fading between vertices.
void ribbon(QSGGeometry* geometry,
            int offset,
            const Carried& string,
            qreal centreY,
            qreal width,
            qreal halfWidth,
            qreal swingPx,
            int segments,
            qreal alphaAtCore) {
    QSGGeometry::ColoredPoint2D* vertices = geometry->vertexDataAsColoredPoint2D();

    const QColor colour = string.colour;
    const auto red = static_cast<uchar>(std::clamp(colour.red(), 0, 255));
    const auto green = static_cast<uchar>(std::clamp(colour.green(), 0, 255));
    const auto blue = static_cast<uchar>(std::clamp(colour.blue(), 0, 255));
    const auto core = static_cast<uchar>(std::clamp<int>(qRound(alphaAtCore * 255), 0, 255));

    for (int step = 0; step <= segments; ++step) {
        const qreal along = static_cast<qreal>(step) / segments;
        const qreal x = along * width;
        const qreal y = centreY + displacement(string, along, swingPx);

        const int at = offset + step * 3;

        // Premultiplied, which is what the scene graph expects of a vertex
        // colour: an edge at no opacity is an edge at no colour.
        vertices[at + 0].set(static_cast<float>(x), static_cast<float>(y - halfWidth), 0, 0, 0, 0);
        vertices[at + 1].set(static_cast<float>(x),
                             static_cast<float>(y),
                             static_cast<uchar>(red * core / 255),
                             static_cast<uchar>(green * core / 255),
                             static_cast<uchar>(blue * core / 255),
                             core);
        vertices[at + 2].set(static_cast<float>(x), static_cast<float>(y + halfWidth), 0, 0, 0, 0);
    }
}

void stitch(QSGGeometry* geometry, int vertexOffset, int indexOffset, int segments) {
    quint16* indices = geometry->indexDataAsUShort();

    for (int step = 0; step < segments; ++step) {
        const auto here = static_cast<quint16>(vertexOffset + step * 3);
        const auto next = static_cast<quint16>(vertexOffset + (step + 1) * 3);
        const int at = indexOffset + step * 12;

        // The upper half of the ribbon, then the lower half.
        indices[at + 0] = here;
        indices[at + 1] = static_cast<quint16>(here + 1);
        indices[at + 2] = next;
        indices[at + 3] = next;
        indices[at + 4] = static_cast<quint16>(here + 1);
        indices[at + 5] = static_cast<quint16>(next + 1);

        indices[at + 6] = static_cast<quint16>(here + 1);
        indices[at + 7] = static_cast<quint16>(here + 2);
        indices[at + 8] = static_cast<quint16>(next + 1);
        indices[at + 9] = static_cast<quint16>(next + 1);
        indices[at + 10] = static_cast<quint16>(here + 2);
        indices[at + 11] = static_cast<quint16>(next + 2);
    }
}

}  // namespace

StringsItem::StringsItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
}

QVariantList StringsItem::strings() const {
    return m_strings;
}

void StringsItem::setStrings(const QVariantList& strings) {
    m_strings = strings;
    emit stringsChanged();
    update();
}

qreal StringsItem::gap() const {
    return m_gap;
}

void StringsItem::setGap(qreal gap) {
    if (qFuzzyCompare(m_gap, gap)) {
        return;
    }

    m_gap = gap;
    emit lookChanged();
    update();
}

qreal StringsItem::thicknessPx() const {
    return m_thicknessPx;
}

void StringsItem::setThicknessPx(qreal thickness) {
    if (qFuzzyCompare(m_thicknessPx, thickness)) {
        return;
    }

    m_thicknessPx = thickness;
    emit lookChanged();
    update();
}

qreal StringsItem::glowWidthPx() const {
    return m_glowWidthPx;
}

void StringsItem::setGlowWidthPx(qreal width) {
    if (qFuzzyCompare(m_glowWidthPx, width)) {
        return;
    }

    m_glowWidthPx = width;
    emit lookChanged();
    update();
}

qreal StringsItem::glow() const {
    return m_glow;
}

void StringsItem::setGlow(qreal glow) {
    if (qFuzzyCompare(m_glow, glow)) {
        return;
    }

    m_glow = glow;
    emit lookChanged();
    update();
}

qreal StringsItem::screenHeight() const {
    return m_screenHeight;
}

void StringsItem::setScreenHeight(qreal height) {
    if (qFuzzyCompare(m_screenHeight, height)) {
        return;
    }

    m_screenHeight = height;
    emit lookChanged();
    update();
}

QSGNode* StringsItem::updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) {
    Q_UNUSED(data)

    const QList<Carried> strings = read(m_strings);
    const qreal across = width();

    if (strings.isEmpty() || across <= 1.0 || height() <= 0.0) {
        delete old;
        return nullptr;
    }

    auto* node = static_cast<QSGGeometryNode*>(old);
    if (node == nullptr) {
        node = new QSGGeometryNode;

        auto* material = new QSGVertexColorMaterial;
        node->setMaterial(material);
        node->setFlag(QSGNode::OwnsMaterial);
    }

    const int segments =
        std::clamp(static_cast<int>(across / kPixelsPerSegment), kFewestSegments, kMostSegments);

    // Two ribbons for each string: the line, and the light around it.
    const bool glowing = m_glow > 0.01 && m_glowWidthPx > 0.5;
    const int ribbons = strings.size() * (glowing ? 2 : 1);

    const int verticesPerRibbon = (segments + 1) * 3;
    const int indicesPerRibbon = segments * 12;

    auto* geometry = node->geometry();
    if (geometry == nullptr || geometry->vertexCount() != ribbons * verticesPerRibbon) {
        geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(),
                                   ribbons * verticesPerRibbon,
                                   ribbons * indicesPerRibbon);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry);
    }

    // What a pixel is here. The scene is laid out at the size of the real
    // screen, so this is one unless something is being drawn smaller.
    const qreal pixel = std::max<qreal>(0.1, m_screenHeight / kReferenceHeight);

    const qreal gapPx = m_gap * m_screenHeight;
    const qreal swingPx = m_screenHeight;
    const qreal middle = height() / 2.0;

    int vertexAt = 0;
    int indexAt = 0;

    for (int index = 0; index < strings.size(); ++index) {
        const Carried& string = strings.at(index);
        const qreal centreY = middle + (index - (strings.size() - 1) / 2.0) * gapPx;

        if (glowing) {
            // Underneath, wider and fainter, brightening with whatever the
            // string is carrying.
            const qreal strength = m_glow * (0.55 + 0.45 * std::clamp(string.energy, 0.0, 1.0));

            ribbon(geometry,
                   vertexAt,
                   string,
                   centreY,
                   across,
                   m_glowWidthPx * pixel,
                   swingPx,
                   segments,
                   kGlowAtTheCore * strength);
            stitch(geometry, vertexAt, indexAt, segments);

            vertexAt += verticesPerRibbon;
            indexAt += indicesPerRibbon;
        }

        // The line itself: half a pixel of fade either side of it, which
        // is what makes a thin line smooth rather than stepped.
        ribbon(geometry,
               vertexAt,
               string,
               centreY,
               across,
               m_thicknessPx * pixel / 2.0 + pixel * 0.75,
               swingPx,
               segments,
               1.0);
        stitch(geometry, vertexAt, indexAt, segments);

        vertexAt += verticesPerRibbon;
        indexAt += indicesPerRibbon;
    }

    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}

}  // namespace lw::view
