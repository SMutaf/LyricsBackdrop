#include "view/ink_item.h"

#include <QByteArray>
#include <QElapsedTimer>
#include <QFile>
#include <QImage>
#include <QMetaObject>
#include <QSize>
#include <QString>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <rhi/qrhi.h>

namespace lw::view {
namespace {

constexpr int kVerticesPerMark = 6;

// The corners of one mark, as two triangles.
constexpr float kCorners[kVerticesPerMark][2] = {
    {-1.0F, -1.0F}, {1.0F, -1.0F}, {-1.0F, 1.0F}, {1.0F, -1.0F}, {1.0F, 1.0F}, {-1.0F, 1.0F}};

// The corners of a quad over a whole target.
constexpr float kWholeTarget[kVerticesPerMark][2] = {
    {0.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, 1.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}};

// How wide the splash filaments are born into.
constexpr float kSpark = 0.016F;

// How long a step may be. A frame that took half a second — a machine that
// stalled — must not throw the ink across the paper when it comes back.
constexpr qreal kLongestStepMs = 40.0;

// Uniform blocks, as the shaders lay them out. Written as offsets rather
// than as structs, because what has to match is the arithmetic the shader
// compiler did and not anything C++ would choose on its own.
constexpr int kSimBlock = 80;
constexpr int kDrawBlock = 48;
constexpr int kWashBlock = 16;
constexpr int kShowBlock = 80;

[[nodiscard]] QShader loaded(const QString& name) {
    QFile file(QStringLiteral(":/lw/view/%1.qsb").arg(name));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    return QShader::fromSerialized(file.readAll());
}

void put(char* block, int at, float value) {
    std::memcpy(block + at, &value, sizeof(float));
}

// How many texels across the square that holds the filaments is.
[[nodiscard]] int acrossFor(int count) {
    int across = 2;
    while (across * across < count && across < 256) {
        across *= 2;
    }

    return across;
}

}  // namespace

// The ink's four passes, and everything they are drawn with.
//
// It is one class because the four are one thing: the state the first
// writes is what the third reads, the sheet the second and third share is
// what the fourth puts on screen, and all of it has to be torn down
// together when the graphics device goes away.
class InkRenderer final : public QQuickRhiItemRenderer {
public:
    void initialize(QRhiCommandBuffer* cb) override;
    void synchronize(QQuickRhiItem* item) override;
    void render(QRhiCommandBuffer* cb) override;

private:
    [[nodiscard]] bool buildShared();
    [[nodiscard]] bool buildState();
    [[nodiscard]] bool buildSheet(const QSize& size);
    [[nodiscard]] bool buildShow(QRhiRenderPassDescriptor* pass);
    [[nodiscard]] bool buildDrawBindings();

    [[nodiscard]] QRhiGraphicsPipeline* makePipeline(const QShader& vertex,
                                                     const QShader& fragment,
                                                     const QRhiVertexInputLayout& layout,
                                                     QRhiShaderResourceBindings* bindings,
                                                     QRhiRenderPassDescriptor* pass,
                                                     QRhiGraphicsPipeline::BlendFactor source,
                                                     QRhiGraphicsPipeline::BlendFactor target,
                                                     bool blended);

    void forgetEverything();
    void nothingToSee(QRhiCommandBuffer* cb);

    QRhi* m_rhi = nullptr;

    // Where every filament is and how fast it is going, in two float
    // textures that take turns: one is read while the other is written,
    // and they swap every frame. This is the whole reason the ink flows
    // rather than being laid out again from nothing.
    std::unique_ptr<QRhiTexture> m_state[2];
    std::unique_ptr<QRhiTextureRenderTarget> m_stateTarget[2];
    std::unique_ptr<QRhiRenderPassDescriptor> m_statePass;
    std::unique_ptr<QRhiShaderResourceBindings> m_simBindings[2];
    std::unique_ptr<QRhiShaderResourceBindings> m_drawBindings[2];

    // The sheet the strands are left on, which is never wiped: it is only
    // washed a little each frame, and what survives the wash is the trail.
    std::unique_ptr<QRhiTexture> m_sheet;
    std::unique_ptr<QRhiTextureRenderTarget> m_sheetTarget;
    std::unique_ptr<QRhiRenderPassDescriptor> m_sheetPass;
    std::unique_ptr<QRhiShaderResourceBindings> m_washBindings;
    std::unique_ptr<QRhiShaderResourceBindings> m_showBindings;

    std::unique_ptr<QRhiBuffer> m_wholeTarget;
    std::unique_ptr<QRhiBuffer> m_marks;

    std::unique_ptr<QRhiBuffer> m_simUniforms;
    std::unique_ptr<QRhiBuffer> m_drawUniforms;
    std::unique_ptr<QRhiBuffer> m_washUniforms;
    std::unique_ptr<QRhiBuffer> m_showUniforms;

    std::unique_ptr<QRhiSampler> m_exact;
    std::unique_ptr<QRhiSampler> m_smooth;

    std::unique_ptr<QRhiGraphicsPipeline> m_sim;
    std::unique_ptr<QRhiGraphicsPipeline> m_wash;
    std::unique_ptr<QRhiGraphicsPipeline> m_draw;
    std::unique_ptr<QRhiGraphicsPipeline> m_show;

    QShader m_quadVertex;
    QShader m_simFragment;
    QShader m_washFragment;
    QShader m_showFragment;
    QShader m_drawVertex;
    QShader m_drawFragment;

    // Which of the two state textures holds the answer from last frame.
    int m_reading = 0;

    int m_count = 0;
    int m_across = 0;
    QSize m_sheetSize;

    bool m_shared = false;
    bool m_uploaded = false;
    bool m_wiped = false;
    bool m_marksWritten = false;

    QElapsedTimer m_since;

    // Everything the item said, taken once a frame while the two threads
    // are not running.
    qreal m_fade = 0.025;
    qreal m_markSize = 0.0016;
    qreal m_strength = 0.3;
    qreal m_emission = 0.55;
    qreal m_coherence = 0.8;
    qreal m_noiseScale = 1.1;
    qreal m_life = 0.5;
    qreal m_settle = 0.0;
    qreal m_clusterBreath = 0.0;
    bool m_added = true;
    qreal m_pinnedStepMs = 0.0;
    QString m_dumpStateTo;
    QString m_pendingDump;
    QRhiReadbackResult m_dumped;
    qreal m_burst = 0.0;
    qreal m_flow = 0.0;
    qreal m_turbulence = 0.0;
    qreal m_detail = 0.0;
    qreal m_travelled = 0.0;
    QPointF m_core;

    QColor m_ink{Qt::white};
    QColor m_inkTo{Qt::white};
    bool m_gradient = false;

    qreal m_depth = 0.4;
    qreal m_fringe = 0.0;
    qreal m_opacity = 1.0;
};

void InkRenderer::forgetEverything() {
    m_sim.reset();
    m_wash.reset();
    m_draw.reset();
    m_show.reset();

    for (auto& bindings : m_simBindings) {
        bindings.reset();
    }
    for (auto& bindings : m_drawBindings) {
        bindings.reset();
    }

    m_washBindings.reset();
    m_showBindings.reset();

    for (auto& target : m_stateTarget) {
        target.reset();
    }
    for (auto& texture : m_state) {
        texture.reset();
    }

    m_statePass.reset();

    m_sheetTarget.reset();
    m_sheet.reset();
    m_sheetPass.reset();

    m_marks.reset();
    m_wholeTarget.reset();

    m_simUniforms.reset();
    m_drawUniforms.reset();
    m_washUniforms.reset();
    m_showUniforms.reset();

    m_exact.reset();
    m_smooth.reset();

    m_shared = false;
    m_uploaded = false;
    m_wiped = false;
    m_marksWritten = false;

    m_across = 0;
    m_sheetSize = {};
}

void InkRenderer::initialize(QRhiCommandBuffer* cb) {
    Q_UNUSED(cb)

    if (m_rhi != rhi()) {
        forgetEverything();
        m_rhi = rhi();
    }
}

void InkRenderer::synchronize(QQuickRhiItem* item) {
    auto* ink = static_cast<InkItem*>(item);

    m_count = std::clamp(ink->count(), 0, InkItem::kMostParticles);

    m_fade = ink->fade();
    m_markSize = ink->markSize();
    m_strength = ink->strength();
    m_emission = ink->emission();
    m_coherence = ink->coherence();
    m_noiseScale = ink->noiseScale();
    m_life = ink->life();
    m_settle = ink->settle();
    m_clusterBreath = ink->clusterBreath();
    m_added = ink->added();
    m_pinnedStepMs = ink->stepMs();

    m_dumpStateTo = ink->dumpStateTo();
    if (!m_dumpStateTo.isEmpty()) {
        ink->setDumpStateTo(QString{});
    }

    m_burst = ink->burst();
    m_flow = ink->flow();
    m_turbulence = ink->turbulence();
    m_detail = ink->detail();
    m_travelled = ink->travelled();
    m_core = ink->core();

    m_ink = ink->color();
    m_inkTo = ink->colorTo();
    m_gradient = ink->gradient();

    m_depth = ink->depth();
    m_fringe = ink->fringe();
    m_opacity = ink->opacity();

    // Whether this device can keep a float texture is something only the
    // renderer knows, and the item is what QML asks. So it is said from
    // here — but not from this thread.
    //
    // This runs on the thread that draws, with the other one stopped. The
    // answer is read by a binding in QML, and sending it straight across
    // would have that binding, and everything it touches, run here. So it
    // is posted instead, and arrives on the thread that owns the item.
    // The cost is one frame of the still sheet before the simulation
    // takes over, which is the right way round: a frame of the plainer
    // picture is a frame of the plainer picture.
    const bool able = m_rhi != nullptr && m_rhi->isTextureFormatSupported(
                                              QRhiTexture::RGBA32F, QRhiTexture::RenderTarget);

    if (able != ink->drawable()) {
        QMetaObject::invokeMethod(
            ink, [ink, able] { ink->setDrawable(able); }, Qt::QueuedConnection);
    }
}

QRhiGraphicsPipeline* InkRenderer::makePipeline(const QShader& vertex,
                                                const QShader& fragment,
                                                const QRhiVertexInputLayout& layout,
                                                QRhiShaderResourceBindings* bindings,
                                                QRhiRenderPassDescriptor* pass,
                                                QRhiGraphicsPipeline::BlendFactor source,
                                                QRhiGraphicsPipeline::BlendFactor target,
                                                bool blended) {
    QRhiGraphicsPipeline* pipeline = m_rhi->newGraphicsPipeline();

    pipeline->setShaderStages(
        {{QRhiShaderStage::Vertex, vertex}, {QRhiShaderStage::Fragment, fragment}});
    pipeline->setVertexInputLayout(layout);
    pipeline->setShaderResourceBindings(bindings);
    pipeline->setRenderPassDescriptor(pass);

    pipeline->setTopology(QRhiGraphicsPipeline::Triangles);
    pipeline->setCullMode(QRhiGraphicsPipeline::None);
    pipeline->setDepthTest(false);
    pipeline->setDepthWrite(false);

    QRhiGraphicsPipeline::TargetBlend blend;
    blend.enable = blended;
    blend.srcColor = source;
    blend.dstColor = target;
    blend.srcAlpha = source;
    blend.dstAlpha = target;
    pipeline->setTargetBlends({blend});

    if (!pipeline->create()) {
        delete pipeline;
        return nullptr;
    }

    return pipeline;
}

bool InkRenderer::buildShared() {
    m_quadVertex = loaded(QStringLiteral("ink_quad.vert"));
    m_simFragment = loaded(QStringLiteral("ink_sim.frag"));
    m_washFragment = loaded(QStringLiteral("ink_wash.frag"));
    m_showFragment = loaded(QStringLiteral("ink_show.frag"));
    m_drawVertex = loaded(QStringLiteral("ink_draw.vert"));
    m_drawFragment = loaded(QStringLiteral("ink_draw.frag"));

    if (!m_quadVertex.isValid() || !m_simFragment.isValid() || !m_washFragment.isValid() ||
        !m_showFragment.isValid() || !m_drawVertex.isValid() || !m_drawFragment.isValid()) {
        return false;
    }

    m_exact.reset(m_rhi->newSampler(QRhiSampler::Nearest,
                                    QRhiSampler::Nearest,
                                    QRhiSampler::None,
                                    QRhiSampler::ClampToEdge,
                                    QRhiSampler::ClampToEdge));
    m_smooth.reset(m_rhi->newSampler(QRhiSampler::Linear,
                                     QRhiSampler::Linear,
                                     QRhiSampler::None,
                                     QRhiSampler::ClampToEdge,
                                     QRhiSampler::ClampToEdge));

    if (!m_exact->create() || !m_smooth->create()) {
        return false;
    }

    m_wholeTarget.reset(
        m_rhi->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof(kWholeTarget)));
    if (!m_wholeTarget->create()) {
        return false;
    }

    const auto makeUniforms = [this](std::unique_ptr<QRhiBuffer>& buffer, int size) {
        buffer.reset(m_rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, size));
        return buffer->create();
    };

    return makeUniforms(m_simUniforms, kSimBlock) && makeUniforms(m_drawUniforms, kDrawBlock) &&
           makeUniforms(m_washUniforms, kWashBlock) && makeUniforms(m_showUniforms, kShowBlock);
}

bool InkRenderer::buildState() {
    const int across = acrossFor(m_count);

    m_across = across;
    m_wiped = false;
    m_marksWritten = false;

    m_sim.reset();
    m_draw.reset();

    for (int which = 0; which < 2; ++which) {
        m_simBindings[which].reset();
        m_drawBindings[which].reset();
        m_stateTarget[which].reset();
        m_state[which].reset();
    }

    m_statePass.reset();

    const QSize size(across, across);

    for (auto& texture : m_state) {
        texture.reset(m_rhi->newTexture(QRhiTexture::RGBA32F, size, 1, QRhiTexture::RenderTarget));
        if (!texture->create()) {
            return false;
        }
    }

    for (int which = 0; which < 2; ++which) {
        QRhiTextureRenderTargetDescription description({m_state[which].get()});
        m_stateTarget[which].reset(m_rhi->newTextureRenderTarget(description));

        if (which == 0) {
            m_statePass.reset(m_stateTarget[0]->newCompatibleRenderPassDescriptor());
        }

        m_stateTarget[which]->setRenderPassDescriptor(m_statePass.get());
        if (!m_stateTarget[which]->create()) {
            return false;
        }
    }

    // The step reads one state and writes the other, so there is a set of
    // bindings for each way round.
    for (int which = 0; which < 2; ++which) {
        m_simBindings[which].reset(m_rhi->newShaderResourceBindings());
        m_simBindings[which]->setBindings(
            {QRhiShaderResourceBinding::uniformBuffer(
                 0, QRhiShaderResourceBinding::FragmentStage, m_simUniforms.get()),
             QRhiShaderResourceBinding::sampledTexture(1,
                                                       QRhiShaderResourceBinding::FragmentStage,
                                                       m_state[which].get(),
                                                       m_exact.get())});

        if (!m_simBindings[which]->create()) {
            return false;
        }
    }

    QRhiVertexInputLayout quadLayout;
    quadLayout.setBindings({QRhiVertexInputBinding(2 * sizeof(float))});
    quadLayout.setAttributes({QRhiVertexInputAttribute(0, 0, QRhiVertexInputAttribute::Float2, 0)});

    m_sim.reset(makePipeline(m_quadVertex,
                             m_simFragment,
                             quadLayout,
                             m_simBindings[0].get(),
                             m_statePass.get(),
                             QRhiGraphicsPipeline::One,
                             QRhiGraphicsPipeline::Zero,
                             false));

    if (m_sim == nullptr) {
        return false;
    }

    m_marks.reset(
        m_rhi->newBuffer(QRhiBuffer::Immutable,
                         QRhiBuffer::VertexBuffer,
                         static_cast<quint32>(m_count) * kVerticesPerMark * 3 * sizeof(float)));

    return m_marks->create();
}

bool InkRenderer::buildDrawBindings() {
    if (m_sheetPass == nullptr || m_state[0] == nullptr) {
        return false;
    }

    m_draw.reset();

    // The marks are drawn from whichever state the step just wrote, so
    // again there is a set for each way round.
    for (int which = 0; which < 2; ++which) {
        m_drawBindings[which].reset(m_rhi->newShaderResourceBindings());
        m_drawBindings[which]->setBindings(
            {QRhiShaderResourceBinding::uniformBuffer(
                 0, QRhiShaderResourceBinding::VertexStage, m_drawUniforms.get()),
             QRhiShaderResourceBinding::sampledTexture(
                 1, QRhiShaderResourceBinding::VertexStage, m_state[which].get(), m_exact.get())});

        if (!m_drawBindings[which]->create()) {
            return false;
        }
    }

    QRhiVertexInputLayout markLayout;
    markLayout.setBindings({QRhiVertexInputBinding(3 * sizeof(float))});
    markLayout.setAttributes(
        {QRhiVertexInputAttribute(0, 0, QRhiVertexInputAttribute::Float2, 0),
         QRhiVertexInputAttribute(0, 1, QRhiVertexInputAttribute::Float, 2 * sizeof(float))});

    // Added rather than laid over: thousands of nearly invisible marks
    // build into a stroke, and a stroke crossing another is darker still.
    m_draw.reset(makePipeline(m_drawVertex,
                              m_drawFragment,
                              markLayout,
                              m_drawBindings[0].get(),
                              m_sheetPass.get(),
                              QRhiGraphicsPipeline::One,
                              QRhiGraphicsPipeline::One,
                              true));

    return m_draw != nullptr;
}

bool InkRenderer::buildSheet(const QSize& size) {
    m_sheetSize = size;
    m_wiped = false;

    m_wash.reset();
    m_show.reset();
    m_showBindings.reset();
    m_washBindings.reset();
    m_sheetTarget.reset();
    m_sheetPass.reset();
    m_sheet.reset();

    // Sixteen bits a channel where there are any: a sheet washed a little
    // every frame in eight would band where the faintest strands are, and
    // the faintest strands are most of the picture.
    const QRhiTexture::Format format =
        m_rhi->isTextureFormatSupported(QRhiTexture::RGBA16F, QRhiTexture::RenderTarget)
            ? QRhiTexture::RGBA16F
            : QRhiTexture::RGBA8;

    m_sheet.reset(m_rhi->newTexture(format, size, 1, QRhiTexture::RenderTarget));
    if (!m_sheet->create()) {
        return false;
    }

    QRhiTextureRenderTargetDescription description({m_sheet.get()});
    m_sheetTarget.reset(
        m_rhi->newTextureRenderTarget(description, QRhiTextureRenderTarget::PreserveColorContents));

    m_sheetPass.reset(m_sheetTarget->newCompatibleRenderPassDescriptor());
    m_sheetTarget->setRenderPassDescriptor(m_sheetPass.get());

    if (!m_sheetTarget->create()) {
        return false;
    }

    m_washBindings.reset(m_rhi->newShaderResourceBindings());
    m_washBindings->setBindings({QRhiShaderResourceBinding::uniformBuffer(
        0, QRhiShaderResourceBinding::FragmentStage, m_washUniforms.get())});

    if (!m_washBindings->create()) {
        return false;
    }

    QRhiVertexInputLayout quadLayout;
    quadLayout.setBindings({QRhiVertexInputBinding(2 * sizeof(float))});
    quadLayout.setAttributes({QRhiVertexInputAttribute(0, 0, QRhiVertexInputAttribute::Float2, 0)});

    // Ordinary transparency over what is there, which carries every pixel
    // the same way towards nothing.
    m_wash.reset(makePipeline(m_quadVertex,
                              m_washFragment,
                              quadLayout,
                              m_washBindings.get(),
                              m_sheetPass.get(),
                              QRhiGraphicsPipeline::SrcAlpha,
                              QRhiGraphicsPipeline::OneMinusSrcAlpha,
                              true));

    if (m_wash == nullptr) {
        return false;
    }

    m_showBindings.reset(m_rhi->newShaderResourceBindings());
    m_showBindings->setBindings(
        {QRhiShaderResourceBinding::uniformBuffer(
             0, QRhiShaderResourceBinding::FragmentStage, m_showUniforms.get()),
         QRhiShaderResourceBinding::sampledTexture(
             1, QRhiShaderResourceBinding::FragmentStage, m_sheet.get(), m_smooth.get())});

    return m_showBindings->create();
}

bool InkRenderer::buildShow(QRhiRenderPassDescriptor* pass) {
    QRhiVertexInputLayout quadLayout;
    quadLayout.setBindings({QRhiVertexInputBinding(2 * sizeof(float))});
    quadLayout.setAttributes({QRhiVertexInputAttribute(0, 0, QRhiVertexInputAttribute::Float2, 0)});

    m_show.reset(makePipeline(m_quadVertex,
                              m_showFragment,
                              quadLayout,
                              m_showBindings.get(),
                              pass,
                              QRhiGraphicsPipeline::One,
                              QRhiGraphicsPipeline::Zero,
                              false));

    return m_show != nullptr;
}

void InkRenderer::nothingToSee(QRhiCommandBuffer* cb) {
    cb->beginPass(renderTarget(), Qt::transparent, {1.0F, 0});
    cb->endPass();
}

void InkRenderer::render(QRhiCommandBuffer* cb) {
    if (m_rhi == nullptr) {
        m_rhi = rhi();
    }

    // A graphics device that cannot draw into a float texture cannot keep
    // the filaments moving from frame to frame, which is the one thing
    // this needs. Whoever put this on screen draws the still sheet.
    const bool able = m_rhi != nullptr && m_rhi->isTextureFormatSupported(
                                              QRhiTexture::RGBA32F, QRhiTexture::RenderTarget);

    if (!able || m_count <= 0) {
        nothingToSee(cb);
        return;
    }

    if (!m_shared) {
        m_shared = buildShared();
        if (!m_shared) {
            nothingToSee(cb);
            return;
        }
    }

    const QSize wanted = renderTarget()->pixelSize();
    if (wanted.isEmpty()) {
        nothingToSee(cb);
        return;
    }

    const bool countChanged = m_across != acrossFor(m_count) || m_marks == nullptr;
    const bool sizeChanged = m_sheetSize != wanted;

    if (countChanged && !buildState()) {
        nothingToSee(cb);
        return;
    }

    if (sizeChanged && !buildSheet(wanted)) {
        nothingToSee(cb);
        return;
    }

    if ((countChanged || sizeChanged) && !buildDrawBindings()) {
        nothingToSee(cb);
        return;
    }

    if (m_show == nullptr && !buildShow(renderTarget()->renderPassDescriptor())) {
        nothingToSee(cb);
        return;
    }

    QRhiResourceUpdateBatch* updates = m_rhi->nextResourceUpdateBatch();

    if (!m_uploaded) {
        updates->uploadStaticBuffer(m_wholeTarget.get(), kWholeTarget);
        m_uploaded = true;
    }

    if (!m_marksWritten) {
        // One vertex per corner per filament, carrying nothing but which
        // filament and which corner. Where it goes is read out of the
        // state as it is drawn, so this is written once.
        QByteArray marks;
        marks.resize(static_cast<qsizetype>(m_count) * kVerticesPerMark * 3 * sizeof(float));
        auto* at = reinterpret_cast<float*>(marks.data());

        for (int mark = 0; mark < m_count; ++mark) {
            for (const auto& corner : kCorners) {
                *at++ = corner[0];
                *at++ = corner[1];
                *at++ = static_cast<float>(mark);
            }
        }

        updates->uploadStaticBuffer(m_marks.get(), marks.constData());
        m_marksWritten = true;
    }

    // How long this frame was. The ink is a thing with a memory, so what
    // moves it is real time rather than a count of frames — and a frame
    // that took half a second does not get to throw it across the paper.
    qreal stepMs = 16.0;
    if (m_pinnedStepMs > 0.0) {
        // Pinned, so that the same ten seconds of ink come out the same
        // twice over and can be rendered faster than they are watched.
        stepMs = std::clamp<qreal>(m_pinnedStepMs, 1.0, kLongestStepMs);
    } else if (m_since.isValid()) {
        stepMs = std::clamp<qreal>(static_cast<qreal>(m_since.restart()), 1.0, kLongestStepMs);
    } else {
        m_since.start();
    }

    const float aspect = m_sheetSize.height() > 0
                             ? static_cast<float>(m_sheetSize.width()) / m_sheetSize.height()
                             : 1.0F;

    {
        char block[kSimBlock] = {};

        put(block, 0, static_cast<float>(stepMs / 1000.0));
        put(block, 4, static_cast<float>(m_travelled));
        put(block, 8, static_cast<float>(m_burst));
        put(block, 12, static_cast<float>(m_flow));
        put(block, 16, static_cast<float>(m_turbulence));
        put(block, 20, static_cast<float>(m_detail));
        put(block, 24, static_cast<float>(0.5 + m_core.x()));
        put(block, 28, static_cast<float>(0.5 + m_core.y()));
        put(block, 32, kSpark);
        put(block, 36, static_cast<float>(m_life));
        put(block, 40, static_cast<float>(m_across));
        put(block, 44, aspect);
        put(block, 48, static_cast<float>(m_settle));
        put(block, 52, static_cast<float>(m_clusterBreath));
        put(block, 56, static_cast<float>(m_emission));
        put(block, 60, static_cast<float>(m_coherence));
        put(block, 64, static_cast<float>(m_noiseScale));

        updates->updateDynamicBuffer(m_simUniforms.get(), 0, kSimBlock, block);
    }

    {
        char block[kDrawBlock] = {};

        put(block, 0, static_cast<float>(m_markSize));
        put(block, 4, static_cast<float>(m_strength));
        put(block, 8, static_cast<float>(m_across));
        put(block, 12, aspect);
        put(block, 16, static_cast<float>(m_burst));
        put(block, 20, static_cast<float>(m_detail));
        put(block, 24, static_cast<float>(stepMs / 1000.0));
        put(block, 28, static_cast<float>(m_travelled));
        put(block, 32, static_cast<float>(m_flow));
        put(block, 36, static_cast<float>(m_life));
        put(block, 40, static_cast<float>(m_emission));
        put(block, 44, static_cast<float>(m_settle));

        updates->updateDynamicBuffer(m_drawUniforms.get(), 0, kDrawBlock, block);
    }

    {
        char block[kWashBlock] = {};

        // How much of the sheet goes this frame, straight from the
        // setting: a gentle wash is a long strand.
        put(block, 0, static_cast<float>(std::clamp<qreal>(m_fade, 0.0, 1.0)));
        updates->updateDynamicBuffer(m_washUniforms.get(), 0, kWashBlock, block);
    }

    {
        char block[kShowBlock] = {};

        // Added to what is behind, or laid over it.
        put(block, 0, m_added ? 0.0F : 1.0F);
        put(block, 4, 0.0F);
        put(block, 8, 0.0F);
        put(block, 12, 0.0F);

        put(block, 16, static_cast<float>(m_ink.redF()));
        put(block, 20, static_cast<float>(m_ink.greenF()));
        put(block, 24, static_cast<float>(m_ink.blueF()));
        put(block, 28, static_cast<float>(m_ink.alphaF()));

        put(block, 32, static_cast<float>(m_inkTo.redF()));
        put(block, 36, static_cast<float>(m_inkTo.greenF()));
        put(block, 40, static_cast<float>(m_inkTo.blueF()));
        put(block, 44, static_cast<float>(m_inkTo.alphaF()));

        put(block, 48, m_gradient ? 1.0F : 0.0F);
        put(block, 52, static_cast<float>(m_depth));
        put(block, 56, static_cast<float>(m_fringe));

        put(block, 64, m_sheetSize.width() > 0 ? 1.0F / m_sheetSize.width() : 0.0F);
        put(block, 68, m_sheetSize.height() > 0 ? 1.0F / m_sheetSize.height() : 0.0F);
        put(block, 72, static_cast<float>(m_opacity));

        updates->updateDynamicBuffer(m_showUniforms.get(), 0, kShowBlock, block);
    }

    // Both states and the sheet start empty. A filament whose state is all
    // nought is one the step treats as never having been born.
    if (!m_wiped) {
        for (auto& target : m_stateTarget) {
            cb->beginPass(target.get(), Qt::transparent, {1.0F, 0}, updates);
            updates = nullptr;
            cb->endPass();
        }

        cb->beginPass(m_sheetTarget.get(), Qt::transparent, {1.0F, 0});
        cb->endPass();

        m_wiped = true;
        updates = m_rhi->nextResourceUpdateBatch();
    }

    const int writing = 1 - m_reading;

    const QRhiCommandBuffer::VertexInput whole(m_wholeTarget.get(), 0);
    const QRhiCommandBuffer::VertexInput marks(m_marks.get(), 0);

    // --- one step of the ink, read from one state and written to the other
    cb->beginPass(m_stateTarget[writing].get(), Qt::transparent, {1.0F, 0}, updates);
    cb->setGraphicsPipeline(m_sim.get());
    cb->setViewport({0.0F, 0.0F, static_cast<float>(m_across), static_cast<float>(m_across)});
    cb->setShaderResources(m_simBindings[m_reading].get());
    cb->setVertexInput(0, 1, &whole);
    cb->draw(kVerticesPerMark);
    cb->endPass();

    // The state, written out as a picture, when somebody asked for one.
    // Red and green are where each filament is; blue and alpha are how
    // fast it is going. One frame's worth, then it stops asking.
    if (!m_dumpStateTo.isEmpty()) {
        m_dumped = {};

        QRhiResourceUpdateBatch* batch = m_rhi->nextResourceUpdateBatch();
        batch->readBackTexture(QRhiReadbackDescription(m_state[writing].get()), &m_dumped);
        cb->resourceUpdate(batch);

        m_pendingDump = m_dumpStateTo;
        m_dumpStateTo.clear();
    }

    // --- the sheet, washed a little and then written on
    cb->beginPass(m_sheetTarget.get(), Qt::transparent, {1.0F, 0});

    const QRhiViewport sheetView(0.0F,
                                 0.0F,
                                 static_cast<float>(m_sheetSize.width()),
                                 static_cast<float>(m_sheetSize.height()));

    cb->setGraphicsPipeline(m_wash.get());
    cb->setViewport(sheetView);
    cb->setShaderResources(m_washBindings.get());
    cb->setVertexInput(0, 1, &whole);
    cb->draw(kVerticesPerMark);

    cb->setGraphicsPipeline(m_draw.get());
    cb->setViewport(sheetView);
    cb->setShaderResources(m_drawBindings[writing].get());
    cb->setVertexInput(0, 1, &marks);
    cb->draw(static_cast<quint32>(m_count) * kVerticesPerMark);

    cb->endPass();

    // --- and the sheet, put on paper
    cb->beginPass(renderTarget(), Qt::transparent, {1.0F, 0});
    cb->setGraphicsPipeline(m_show.get());
    cb->setViewport(
        {0.0F, 0.0F, static_cast<float>(wanted.width()), static_cast<float>(wanted.height())});
    cb->setShaderResources(m_showBindings.get());
    cb->setVertexInput(0, 1, &whole);
    cb->draw(kVerticesPerMark);
    cb->endPass();

    m_reading = writing;

    if (!m_pendingDump.isEmpty() && !m_dumped.data.isEmpty()) {
        // Floats, four to a filament, as they came off the card.
        const int side = m_across;
        QImage picture(side, side, QImage::Format_RGBA8888);

        const auto* values = reinterpret_cast<const float*>(m_dumped.data.constData());
        for (int row = 0; row < side; ++row) {
            for (int column = 0; column < side; ++column) {
                const float* at = values + (static_cast<qsizetype>(row) * side + column) * 4;

                const auto toByte = [](float value, float over) {
                    return static_cast<int>(
                        std::clamp<float>((value / over) * 255.0F, 0.0F, 255.0F));
                };

                picture.setPixelColor(column,
                                      row,
                                      QColor(toByte(at[0], 1.0F),
                                             toByte(at[1], 1.0F),
                                             toByte(std::abs(at[2]), 2.0F),
                                             255));
            }
        }

        picture.save(m_pendingDump);
        m_pendingDump.clear();
        m_dumped = {};
    }
}

// --- what the item carries -----------------------------------------------

InkItem::InkItem(QQuickItem* parent) : QQuickRhiItem(parent) {
    // The sheet is put on screen already carrying its own opacity, so the
    // scene blends it rather than drawing it over everything.
    setAlphaBlending(true);
}

InkItem::~InkItem() = default;

int InkItem::count() const {
    return m_count;
}

void InkItem::setCount(int count) {
    const int wanted = std::clamp(count, 0, kMostParticles);
    if (m_count == wanted) {
        return;
    }

    m_count = wanted;
    emit shapeChanged();
    update();
}

qreal InkItem::fade() const {
    return m_fade;
}

void InkItem::setFade(qreal fade) {
    if (qFuzzyCompare(m_fade, fade)) {
        return;
    }

    m_fade = fade;
    emit lookChanged();
    update();
}

qreal InkItem::markSize() const {
    return m_markSize;
}

void InkItem::setMarkSize(qreal markSize) {
    if (qFuzzyCompare(m_markSize, markSize)) {
        return;
    }

    m_markSize = markSize;
    emit lookChanged();
    update();
}

qreal InkItem::strength() const {
    return m_strength;
}

void InkItem::setStrength(qreal strength) {
    if (qFuzzyCompare(m_strength, strength)) {
        return;
    }

    m_strength = strength;
    emit lookChanged();
    update();
}

qreal InkItem::emission() const {
    return m_emission;
}

void InkItem::setEmission(qreal emission) {
    if (qFuzzyCompare(m_emission, emission)) {
        return;
    }

    m_emission = emission;
    emit lookChanged();
    update();
}

qreal InkItem::coherence() const {
    return m_coherence;
}

void InkItem::setCoherence(qreal coherence) {
    if (qFuzzyCompare(m_coherence, coherence)) {
        return;
    }

    m_coherence = coherence;
    emit lookChanged();
    update();
}

qreal InkItem::noiseScale() const {
    return m_noiseScale;
}

void InkItem::setNoiseScale(qreal noiseScale) {
    if (qFuzzyCompare(m_noiseScale, noiseScale)) {
        return;
    }

    m_noiseScale = noiseScale;
    emit lookChanged();
    update();
}

qreal InkItem::life() const {
    return m_life;
}

void InkItem::setLife(qreal life) {
    if (qFuzzyCompare(m_life, life)) {
        return;
    }

    m_life = life;
    emit lookChanged();
    update();
}

qreal InkItem::settle() const {
    return m_settle;
}

void InkItem::setSettle(qreal settle) {
    if (qFuzzyCompare(m_settle, settle)) {
        return;
    }

    m_settle = settle;
    emit movedChanged();
    update();
}

qreal InkItem::clusterBreath() const {
    return m_clusterBreath;
}

void InkItem::setClusterBreath(qreal breath) {
    if (qFuzzyCompare(m_clusterBreath, breath)) {
        return;
    }

    m_clusterBreath = breath;
    emit movedChanged();
    update();
}

QString InkItem::dumpStateTo() const {
    return m_dumpStateTo;
}

void InkItem::setDumpStateTo(const QString& path) {
    if (m_dumpStateTo == path) {
        return;
    }

    m_dumpStateTo = path;
    emit lookChanged();
    update();
}

qreal InkItem::stepMs() const {
    return m_stepMs;
}

void InkItem::setStepMs(qreal stepMs) {
    if (qFuzzyCompare(m_stepMs, stepMs)) {
        return;
    }

    m_stepMs = stepMs;
    emit lookChanged();
    update();
}

bool InkItem::added() const {
    return m_added;
}

void InkItem::setAdded(bool added) {
    if (m_added == added) {
        return;
    }

    m_added = added;
    emit lookChanged();
    update();
}

qreal InkItem::burst() const {
    return m_burst;
}

void InkItem::setBurst(qreal burst) {
    if (qFuzzyCompare(m_burst, burst)) {
        return;
    }

    m_burst = burst;
    emit movedChanged();
    update();
}

qreal InkItem::flow() const {
    return m_flow;
}

void InkItem::setFlow(qreal flow) {
    if (qFuzzyCompare(m_flow, flow)) {
        return;
    }

    m_flow = flow;
    emit movedChanged();
    update();
}

qreal InkItem::turbulence() const {
    return m_turbulence;
}

void InkItem::setTurbulence(qreal turbulence) {
    if (qFuzzyCompare(m_turbulence, turbulence)) {
        return;
    }

    m_turbulence = turbulence;
    emit movedChanged();
    update();
}

qreal InkItem::detail() const {
    return m_detail;
}

void InkItem::setDetail(qreal detail) {
    if (qFuzzyCompare(m_detail, detail)) {
        return;
    }

    m_detail = detail;
    emit movedChanged();
    update();
}

qreal InkItem::travelled() const {
    return m_travelled;
}

void InkItem::setTravelled(qreal travelled) {
    if (qFuzzyCompare(m_travelled, travelled)) {
        return;
    }

    m_travelled = travelled;
    emit movedChanged();
    update();
}

QPointF InkItem::core() const {
    return m_core;
}

void InkItem::setCore(const QPointF& core) {
    if (m_core == core) {
        return;
    }

    m_core = core;
    emit movedChanged();
    update();
}

QColor InkItem::color() const {
    return m_color;
}

void InkItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }

    m_color = color;
    emit lookChanged();
    update();
}

QColor InkItem::colorTo() const {
    return m_colorTo;
}

void InkItem::setColorTo(const QColor& color) {
    if (m_colorTo == color) {
        return;
    }

    m_colorTo = color;
    emit lookChanged();
    update();
}

bool InkItem::gradient() const {
    return m_gradient;
}

void InkItem::setGradient(bool gradient) {
    if (m_gradient == gradient) {
        return;
    }

    m_gradient = gradient;
    emit lookChanged();
    update();
}

qreal InkItem::depth() const {
    return m_depth;
}

void InkItem::setDepth(qreal depth) {
    if (qFuzzyCompare(m_depth, depth)) {
        return;
    }

    m_depth = depth;
    emit lookChanged();
    update();
}

qreal InkItem::fringe() const {
    return m_fringe;
}

void InkItem::setFringe(qreal fringe) {
    if (qFuzzyCompare(m_fringe, fringe)) {
        return;
    }

    m_fringe = fringe;
    emit lookChanged();
    update();
}

bool InkItem::drawable() const {
    return m_drawable;
}

void InkItem::setDrawable(bool drawable) {
    if (m_drawable == drawable) {
        return;
    }

    // Posted here by the renderer rather than called from it, so that the
    // bindings this wakes up run on the thread that owns them.
    m_drawable = drawable;
    emit drawableChanged();
}

QQuickRhiItemRenderer* InkItem::createRenderer() {
    return new InkRenderer;
}

}  // namespace lw::view
