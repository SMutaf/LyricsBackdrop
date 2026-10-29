#include "view/scene_materials.h"

#include <QByteArray>
#include <QMatrix4x4>
#include <QString>

#include <cstring>

namespace lw::view {
namespace {

// Where each number sits in the block the shaders read. The matrix comes
// first because that is what the scene graph fills in, and the rest follow it
// in the order they are declared.
constexpr int kMatrixAt = 0;
constexpr int kMatrixBytes = 64;
constexpr int kOpacityAt = 64;

void writeCommon(QSGMaterialShader::RenderState& state, char* block) {
    if (state.isMatrixDirty()) {
        const QMatrix4x4 matrix = state.combinedMatrix();
        std::memcpy(block + kMatrixAt, matrix.constData(), kMatrixBytes);
    }

    if (state.isOpacityDirty()) {
        const float opacity = static_cast<float>(state.opacity());
        std::memcpy(block + kOpacityAt, &opacity, sizeof(float));
    }
}

void writeFloat(char* block, int at, float value) {
    std::memcpy(block + at, &value, sizeof(float));
}

// The shaders themselves. Each is built once by the renderer and asked for
// its numbers every frame it draws.
class BarShader final : public QSGMaterialShader {
public:
    BarShader() {
        setShaderFileName(VertexStage, QStringLiteral(":/lw/view/bar.vert.qsb"));
        setShaderFileName(FragmentStage, QStringLiteral(":/lw/view/bar.frag.qsb"));
    }

    bool updateUniformData(RenderState& state,
                           QSGMaterial* newMaterial,
                           QSGMaterial* oldMaterial) override {
        Q_UNUSED(oldMaterial)

        QByteArray* uniforms = state.uniformData();
        char* block = uniforms->data();

        writeCommon(state, block);

        // The material's own numbers are written every time rather than
        // when something says they changed: there are three of them, and
        // asking would cost more than writing.
        const auto* material = static_cast<const BarMaterial*>(newMaterial);
        writeFloat(block, 68, material->glow);
        writeFloat(block, 72, material->glowMargin);
        writeFloat(block, 76, material->fadeAtTheFloor);

        return true;
    }
};

class StringShader final : public QSGMaterialShader {
public:
    StringShader() {
        setShaderFileName(VertexStage, QStringLiteral(":/lw/view/string.vert.qsb"));
        setShaderFileName(FragmentStage, QStringLiteral(":/lw/view/string.frag.qsb"));
    }

    bool updateUniformData(RenderState& state,
                           QSGMaterial* newMaterial,
                           QSGMaterial* oldMaterial) override {
        Q_UNUSED(oldMaterial)

        QByteArray* uniforms = state.uniformData();
        char* block = uniforms->data();

        writeCommon(state, block);

        const auto* material = static_cast<const StringMaterial*>(newMaterial);
        writeFloat(block, 68, material->glowWidth);

        return true;
    }
};

[[nodiscard]] int comparedAsFloats(const float* ours, const float* theirs, int count) {
    for (int at = 0; at < count; ++at) {
        if (ours[at] < theirs[at]) {
            return -1;
        }
        if (ours[at] > theirs[at]) {
            return 1;
        }
    }

    return 0;
}

}  // namespace

void BarVertex::set(qreal atX,
                    qreal atY,
                    uchar r,
                    uchar g,
                    uchar b,
                    uchar a,
                    qreal acrossPx,
                    qreal upPx,
                    qreal halfWidePx,
                    qreal bottomPx,
                    qreal topPx,
                    qreal cornerPx,
                    qreal standingPx) {
    x = static_cast<float>(atX);
    y = static_cast<float>(atY);

    red = r;
    green = g;
    blue = b;
    alpha = a;

    across = static_cast<float>(acrossPx);
    up = static_cast<float>(upPx);

    halfWide = static_cast<float>(halfWidePx);
    bottom = static_cast<float>(bottomPx);
    top = static_cast<float>(topPx);
    corner = static_cast<float>(cornerPx);

    fade = static_cast<float>(standingPx);
}

const QSGGeometry::AttributeSet& barAttributes() {
    static QSGGeometry::Attribute attributes[] = {
        QSGGeometry::Attribute::createWithAttributeType(
            0, 2, QSGGeometry::FloatType, QSGGeometry::PositionAttribute),
        QSGGeometry::Attribute::createWithAttributeType(
            1, 4, QSGGeometry::UnsignedByteType, QSGGeometry::ColorAttribute),
        QSGGeometry::Attribute::createWithAttributeType(
            2, 2, QSGGeometry::FloatType, QSGGeometry::UnknownAttribute),
        QSGGeometry::Attribute::createWithAttributeType(
            3, 4, QSGGeometry::FloatType, QSGGeometry::UnknownAttribute),
        QSGGeometry::Attribute::createWithAttributeType(
            4, 1, QSGGeometry::FloatType, QSGGeometry::UnknownAttribute),
    };

    static QSGGeometry::AttributeSet set = {5, sizeof(BarVertex), attributes};
    return set;
}

void StringVertex::set(qreal atX,
                       qreal atY,
                       uchar r,
                       uchar g,
                       uchar b,
                       uchar a,
                       qreal acrossPx,
                       qreal halfThickPx,
                       qreal litHere) {
    x = static_cast<float>(atX);
    y = static_cast<float>(atY);

    red = r;
    green = g;
    blue = b;
    alpha = a;

    across = static_cast<float>(acrossPx);
    halfThick = static_cast<float>(halfThickPx);
    lit = static_cast<float>(litHere);
}

const QSGGeometry::AttributeSet& stringAttributes() {
    static QSGGeometry::Attribute attributes[] = {
        QSGGeometry::Attribute::createWithAttributeType(
            0, 2, QSGGeometry::FloatType, QSGGeometry::PositionAttribute),
        QSGGeometry::Attribute::createWithAttributeType(
            1, 4, QSGGeometry::UnsignedByteType, QSGGeometry::ColorAttribute),
        QSGGeometry::Attribute::createWithAttributeType(
            2, 3, QSGGeometry::FloatType, QSGGeometry::UnknownAttribute),
    };

    static QSGGeometry::AttributeSet set = {3, sizeof(StringVertex), attributes};
    return set;
}

BarMaterial::BarMaterial() {
    setFlag(Blending, true);
}

QSGMaterialType* BarMaterial::type() const {
    static QSGMaterialType kind;
    return &kind;
}

QSGMaterialShader* BarMaterial::createShader(QSGRendererInterface::RenderMode mode) const {
    Q_UNUSED(mode)

    // The renderer takes it from here and owns it for as long as it draws
    // with it, which is what this call is for.
    return new BarShader;
}

int BarMaterial::compare(const QSGMaterial* other) const {
    const auto* theirs = static_cast<const BarMaterial*>(other);

    const float ours[] = {glow, glowMargin, fadeAtTheFloor};
    const float them[] = {theirs->glow, theirs->glowMargin, theirs->fadeAtTheFloor};

    return comparedAsFloats(ours, them, 3);
}

StringMaterial::StringMaterial() {
    setFlag(Blending, true);
}

QSGMaterialType* StringMaterial::type() const {
    static QSGMaterialType kind;
    return &kind;
}

QSGMaterialShader* StringMaterial::createShader(QSGRendererInterface::RenderMode mode) const {
    Q_UNUSED(mode)

    return new StringShader;
}

int StringMaterial::compare(const QSGMaterial* other) const {
    const auto* theirs = static_cast<const StringMaterial*>(other);

    const float ours[] = {glowWidth};
    const float them[] = {theirs->glowWidth};

    return comparedAsFloats(ours, them, 1);
}

}  // namespace lw::view
