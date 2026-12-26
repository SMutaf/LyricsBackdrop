#include "view/statue_item.h"

#include "view/statue.h"

#include <QFile>
#include <QLoggingCategory>
#include <QMatrix4x4>
#include <QString>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <rhi/qrhi.h>
#include <vector>

namespace lw::view {
namespace {

Q_LOGGING_CATEGORY(logStatue, "lw.view.statue")

// Four looks at every pixel, so that where the body hides a leaf there is no stair.
constexpr int kLooks = 4;

// A matrix and the size of what is drawn on, as the shader lays them out.
constexpr quint32 kMatrixSize = 64;
constexpr quint32 kBlockSize = 80;

[[nodiscard]] QShader loaded(const QString& name) {
    QFile file(QStringLiteral(":/lw/view/%1.qsb").arg(name));
    return file.open(QIODevice::ReadOnly) ? QShader::fromSerialized(file.readAll()) : QShader{};
}

[[nodiscard]] quint32 bytesOf(std::size_t many, std::size_t each) {
    return static_cast<quint32>(many * each);
}

}  // namespace

class StatueRenderer final : public QQuickRhiItemRenderer {
public:
    void initialize(QRhiCommandBuffer* cb) override;
    void synchronize(QQuickRhiItem* item) override;
    void render(QRhiCommandBuffer* cb) override;

private:
    [[nodiscard]] bool build();
    [[nodiscard]] std::unique_ptr<QRhiGraphicsPipeline> pipeline(bool solid) const;
    [[nodiscard]] bool room(std::unique_ptr<QRhiBuffer>& buffer, QRhiBuffer::UsageFlag use, quint32 bytes) const;
    void forget();

    Statue m_statue;
    std::vector<Statue::Corner> m_corners;
    std::vector<quint32> m_leaves;

    QRhi* m_rhi = nullptr;
    std::unique_ptr<QRhiBuffer> m_block;
    std::unique_ptr<QRhiBuffer> m_places;
    std::unique_ptr<QRhiBuffer> m_bodyOrder;
    std::unique_ptr<QRhiBuffer> m_leafOrder;
    std::unique_ptr<QRhiShaderResourceBindings> m_bindings;
    std::unique_ptr<QRhiGraphicsPipeline> m_solid;
    std::unique_ptr<QRhiGraphicsPipeline> m_laid;
    int m_samples = 0;
    bool m_bodySent = false;

    // What the item said, taken while neither thread runs.
    qreal m_turned = 0.0;
    qreal m_time = 0.0;
    qreal m_wind = 0.0;
    qreal m_unit = 0.0;
    qreal m_width = 0.0;
    QPointF m_middle;
};

void StatueRenderer::forget() {
    m_solid.reset();
    m_laid.reset();
    m_bindings.reset();
    m_block.reset();
    m_places.reset();
    m_bodyOrder.reset();
    m_leafOrder.reset();
    m_bodySent = false;
}

void StatueRenderer::initialize(QRhiCommandBuffer* /*cb*/) {
    // Another device, or another number of looks at a pixel: nothing made for the one can be
    // used with the other.
    const int samples = renderTarget()->sampleCount();
    if (m_rhi != rhi() || m_samples != samples) {
        forget();
        m_rhi = rhi();
        m_samples = samples;
    }
}

void StatueRenderer::synchronize(QQuickRhiItem* item) {
    const auto* statue = static_cast<StatueItem*>(item);
    m_turned = statue->turned();
    m_time = statue->time();
    m_wind = statue->wind();
    m_unit = statue->unit();
    m_width = statue->width();
    m_middle = statue->middle();
}

// The body writes how near it is, and the leaves, which are laid over one another, only ask.
std::unique_ptr<QRhiGraphicsPipeline> StatueRenderer::pipeline(bool solid) const {
    const QShader vertex = loaded(QStringLiteral("statue.vert"));
    const QShader fragment = loaded(QStringLiteral("statue.frag"));
    if (!vertex.isValid() || !fragment.isValid()) {
        qCWarning(logStatue) << "a shader is missing from the resources";
        return nullptr;
    }

    std::unique_ptr<QRhiGraphicsPipeline> made(m_rhi->newGraphicsPipeline());
    made->setShaderStages({{QRhiShaderStage::Vertex, vertex}, {QRhiShaderStage::Fragment, fragment}});

    using Attribute = QRhiVertexInputAttribute;
    using Corner = Statue::Corner;
    QRhiVertexInputLayout layout;
    layout.setBindings({QRhiVertexInputBinding(sizeof(Corner))});
    layout.setAttributes({Attribute(0, 0, Attribute::Float3, offsetof(Corner, x)),
                          Attribute(0, 1, Attribute::Float2, offsetof(Corner, tone)),
                          Attribute(0, 2, Attribute::Float2, offsetof(Corner, across))});
    made->setVertexInputLayout(layout);
    made->setShaderResourceBindings(m_bindings.get());
    made->setRenderPassDescriptor(renderTarget()->renderPassDescriptor());
    made->setSampleCount(m_samples);
    made->setTopology(QRhiGraphicsPipeline::Triangles);
    made->setCullMode(QRhiGraphicsPipeline::None);
    made->setDepthTest(true);
    made->setDepthWrite(solid);
    made->setDepthOp(QRhiGraphicsPipeline::LessOrEqual);

    QRhiGraphicsPipeline::TargetBlend blend;
    blend.enable = !solid;
    blend.srcColor = QRhiGraphicsPipeline::One;
    blend.dstColor = QRhiGraphicsPipeline::OneMinusSrcAlpha;
    blend.srcAlpha = QRhiGraphicsPipeline::One;
    blend.dstAlpha = QRhiGraphicsPipeline::OneMinusSrcAlpha;
    made->setTargetBlends({blend});

    if (!made->create()) {
        qCWarning(logStatue) << "a pipeline would not build";
        return nullptr;
    }
    return made;
}

bool StatueRenderer::build() {
    m_block.reset(m_rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, kBlockSize));
    if (!m_block->create()) {
        return false;
    }
    m_bindings.reset(m_rhi->newShaderResourceBindings());
    m_bindings->setBindings(
        {QRhiShaderResourceBinding::uniformBuffer(0, QRhiShaderResourceBinding::VertexStage, m_block.get())});
    if (!m_bindings->create()) {
        return false;
    }
    m_solid = pipeline(true);
    m_laid = pipeline(false);
    return m_solid != nullptr && m_laid != nullptr;
}

// A buffer that holds at least so much, which is made anew only where it does not.
bool StatueRenderer::room(std::unique_ptr<QRhiBuffer>& buffer, QRhiBuffer::UsageFlag use, quint32 bytes) const {
    if (buffer != nullptr && buffer->size() >= bytes) {
        return true;
    }
    buffer.reset(m_rhi->newBuffer(QRhiBuffer::Dynamic, use, bytes));
    return buffer->create();
}

void StatueRenderer::render(QRhiCommandBuffer* cb) {
    const QSize size = renderTarget()->pixelSize();
    const bool ready = m_width > 0.0 && m_unit > 0.0 && !size.isEmpty() && (m_laid != nullptr || build());
    if (!ready) {
        cb->beginPass(renderTarget(), Qt::transparent, {1.0F, 0});
        cb->endPass();
        return;
    }

    const double sharp = size.width() / m_width;
    m_statue.lay({m_unit * sharp, m_middle * sharp}, m_turned, m_time, m_wind, m_corners, m_leaves);

    const std::vector<quint32>& body = m_statue.body();
    const quint32 places = bytesOf(m_corners.size(), sizeof(m_corners[0]));
    const quint32 leaves = bytesOf(m_leaves.size(), sizeof(quint32));
    // As many of the stretches of a leaf are seen as there are, however she is turned, but
    // for the breaks: room for all of them once is room for good.
    const bool held = room(m_places, QRhiBuffer::VertexBuffer, places) &&
                      room(m_leafOrder, QRhiBuffer::IndexBuffer,
                           bytesOf(m_corners.size() * 3, sizeof(quint32)));
    if (m_bodyOrder == nullptr) {
        m_bodyOrder.reset(m_rhi->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::IndexBuffer,
                                           bytesOf(body.size(), sizeof(quint32))));
        m_bodySent = false;
        if (!m_bodyOrder->create()) {
            m_bodyOrder.reset();
        }
    }

    QRhiResourceUpdateBatch* updates = m_rhi->nextResourceUpdateBatch();
    if (held && m_bodyOrder != nullptr) {
        if (!m_bodySent) {
            updates->uploadStaticBuffer(m_bodyOrder.get(), body.data());
            m_bodySent = true;
        }
        updates->updateDynamicBuffer(m_places.get(), 0, places, m_corners.data());
        updates->updateDynamicBuffer(m_leafOrder.get(), 0, leaves, m_leaves.data());

        const QMatrix4x4 matrix = m_rhi->clipSpaceCorrMatrix();
        const float drawnOn[2] = {static_cast<float>(size.width()), static_cast<float>(size.height())};
        updates->updateDynamicBuffer(m_block.get(), 0, kMatrixSize, matrix.constData());
        updates->updateDynamicBuffer(m_block.get(), kMatrixSize, sizeof(drawnOn), drawnOn);
    }

    cb->beginPass(renderTarget(), Qt::transparent, {1.0F, 0}, updates);
    if (held && m_bodyOrder != nullptr) {
        const QRhiCommandBuffer::VertexInput input(m_places.get(), 0);
        const QRhiViewport whole(0, 0, static_cast<float>(size.width()), static_cast<float>(size.height()));

        cb->setGraphicsPipeline(m_solid.get());
        cb->setViewport(whole);
        cb->setShaderResources();
        cb->setVertexInput(0, 1, &input, m_bodyOrder.get(), 0, QRhiCommandBuffer::IndexUInt32);
        cb->drawIndexed(static_cast<quint32>(body.size()));

        cb->setGraphicsPipeline(m_laid.get());
        cb->setViewport(whole);
        cb->setShaderResources();
        cb->setVertexInput(0, 1, &input, m_leafOrder.get(), 0, QRhiCommandBuffer::IndexUInt32);
        cb->drawIndexed(static_cast<quint32>(m_leaves.size()));
    }
    cb->endPass();
}

// --- the item ----------------------------------------------------------------------------------

StatueItem::StatueItem(QQuickItem* parent) : QQuickRhiItem(parent) {
    setSampleCount(kLooks);
    setAlphaBlending(true);
}

QQuickRhiItemRenderer* StatueItem::createRenderer() {
    return new StatueRenderer;
}

void StatueItem::set(qreal& own, qreal value) {
    if (own == value) {
        return;
    }
    own = value;
    emit changed();
    update();
}

qreal StatueItem::turned() const {
    return m_turned;
}

void StatueItem::setTurned(qreal turned) {
    set(m_turned, turned);
}

qreal StatueItem::time() const {
    return m_time;
}

void StatueItem::setTime(qreal time) {
    set(m_time, time);
}

qreal StatueItem::wind() const {
    return m_wind;
}

void StatueItem::setWind(qreal wind) {
    set(m_wind, std::clamp(wind, 0.0, 1.0));
}

qreal StatueItem::unit() const {
    return m_unit;
}

void StatueItem::setUnit(qreal unit) {
    set(m_unit, unit);
}

QPointF StatueItem::middle() const {
    return m_middle;
}

void StatueItem::setMiddle(const QPointF& middle) {
    if (m_middle == middle) {
        return;
    }
    m_middle = middle;
    emit changed();
    update();
}

QVector4D StatueItem::eye() const {
    return {static_cast<float>(Statue::kFar), static_cast<float>(Statue::kDownSine),
            static_cast<float>(Statue::kDownCosine), static_cast<float>(Statue::kMiddle)};
}

}  // namespace lw::view
