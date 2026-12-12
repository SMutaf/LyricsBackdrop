#include "view/ink_item.h"

#include <QByteArray>
#include <QElapsedTimer>
#include <QFile>
#include <QImage>
#include <QLoggingCategory>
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

// Why nothing is being drawn, when nothing is being drawn.
//
// Every one of these is a pipeline or a texture the graphics device would
// not give us, and every one of them ends in a blank item that looks
// exactly like a blank item for any other reason. Without this the only way
// to tell them apart is to guess.
Q_LOGGING_CATEGORY(logInk, "lw.view.ink")

constexpr int kVerticesPerPiece = 6;

// The corners of one piece of a strand, as two triangles: along the piece
// in x, across it in y.
constexpr float kCorners[kVerticesPerPiece][2] = {
    {-1.0F, -1.0F}, {1.0F, -1.0F}, {-1.0F, 1.0F}, {1.0F, -1.0F}, {1.0F, 1.0F}, {-1.0F, 1.0F}};

// The corners of a quad over a whole target.
constexpr float kWholeTarget[kVerticesPerPiece][2] = {
    {0.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, 1.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}};

// How wide the splash filaments are born into.
//
// Not a point. Every strand starting from one spot puts every strand's
// brightest end on one pixel, and a few hundred of those is a white disc
// with no shape in it at all. Born over a small knot instead, the core is
// dense and still a tangle.
constexpr float kSpark = 0.03F;

// How long a step may be. A frame that took half a second — a machine that
// stalled — must not throw the ink across the paper when it comes back.
constexpr qreal kLongestStepMs = 40.0;

// How fast the field itself turns over, in turns a second.
//
// It is slow, and it is its own clock. Sampling the field at how far the
// ink has travelled tied the two together: a loud passage shook the field
// as well as running the ink through it faster, so a filament never got
// round a vortex because the vortex had gone. What curls has to hold still
// enough to be curled around.
constexpr qreal kFieldTurnsPerSecond = 0.05;

// Uniform blocks, as the shaders lay them out. Written as offsets rather
// than as structs, because what has to match is the arithmetic the shader
// compiler did and not anything C++ would choose on its own.
constexpr int kSimBlock = 112;
constexpr int kHistoryBlock = 32;
constexpr int kLineBlock = 112;
constexpr int kFadeBlock = 64;
constexpr int kVeilBlock = 32;

// How the veils of a drop are kept: the share of them still there after a
// second, how much is cut away every second regardless, how fast they are
// carried out from the core, and how quickly layers of them build to the
// full colour. See the fade for why there are two ways of taking it away.
constexpr float kVeilKeep = 0.3F;
constexpr float kVeilCut = 0.2F;
constexpr float kVeilSpread = 0.06F;
constexpr float kVeilGain = 1.1F;

// How much ink a strand lays on the sheet, against what it draws on the
// screen. The sheet is kept between frames, so a strand passing over the
// same place lays it down again and again.
constexpr float kVeilLaid = 0.032F;

// And how fine the sheet is against the paper. Half: it only ever holds
// soft things, and a quarter of the pixels is a quarter of the work.
constexpr int kSheetShrink = 2;

// How tall the shape a drop rests in is, against the birthplace: the same
// as the step gathers the filaments into.
constexpr float kRestingHeart = 2.2F * 1.45F * 2.0F * 0.9F;
constexpr float kRestingDot = 1.2F * 1.45F * 2.0F;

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

}  // namespace

// The ink's three passes, and everything they are drawn with.
//
// It is one class because the three are one thing: the state the step
// writes is what the record reads, the record is what the strands are drawn
// from, and all of it has to be torn down together when the graphics device
// goes away.
//
// There is no sheet here any more. A sheet washed a little every frame
// keeps a little of everything forever, and a little of everything is a
// haze — so instead every filament keeps the last few dozen places it has
// been and the strand is the line through them. Nothing survives a frame
// except that record.
class InkRenderer final : public QQuickRhiItemRenderer {
public:
    void initialize(QRhiCommandBuffer* cb) override;
    void synchronize(QQuickRhiItem* item) override;
    void render(QRhiCommandBuffer* cb) override;

private:
    [[nodiscard]] bool buildShared();
    [[nodiscard]] bool buildState();
    [[nodiscard]] bool buildHistory();
    [[nodiscard]] bool buildLines(QRhiRenderPassDescriptor* pass);
    [[nodiscard]] bool buildSheet(const QSize& size, QRhiRenderPassDescriptor* pass);
    void forgetTheSheet();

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
    void writeTheState();
    void writeTheTrails();

    QRhi* m_rhi = nullptr;

    // Where every filament is and how fast it is going, in two float
    // textures that take turns: one is read while the other is written,
    // and they swap every frame. This is the whole reason the ink flows
    // rather than being laid out again from nothing.
    std::unique_ptr<QRhiTexture> m_state[2];
    std::unique_ptr<QRhiTextureRenderTarget> m_stateTarget[2];
    std::unique_ptr<QRhiRenderPassDescriptor> m_statePass;
    std::unique_ptr<QRhiShaderResourceBindings> m_simBindings[2];

    // And where each of them has been: a column per filament, a row per
    // moment, written whole every frame with one row new and the rest
    // carried over. Two of these for the same reason as the state — a
    // graphics card will not read the texture it is writing.
    std::unique_ptr<QRhiTexture> m_history[2];
    std::unique_ptr<QRhiTextureRenderTarget> m_historyTarget[2];
    std::unique_ptr<QRhiRenderPassDescriptor> m_historyPass;
    std::unique_ptr<QRhiShaderResourceBindings> m_recordBindings[2];
    std::unique_ptr<QRhiShaderResourceBindings> m_lineBindings[2];

    std::unique_ptr<QRhiBuffer> m_wholeTarget;
    std::unique_ptr<QRhiBuffer> m_pieces;

    std::unique_ptr<QRhiBuffer> m_simUniforms;
    std::unique_ptr<QRhiBuffer> m_historyUniforms;
    std::unique_ptr<QRhiBuffer> m_lineUniforms;

    std::unique_ptr<QRhiSampler> m_exact;

    std::unique_ptr<QRhiGraphicsPipeline> m_sim;
    std::unique_ptr<QRhiGraphicsPipeline> m_record;
    std::unique_ptr<QRhiGraphicsPipeline> m_lines;

    // The sheet a drop's veils are kept on, only while there is a drop:
    // two of it taking turns like everything else, the strands laid onto
    // it, and the sheet laid onto the paper.
    std::unique_ptr<QRhiTexture> m_sheet[2];
    std::unique_ptr<QRhiTextureRenderTarget> m_sheetTarget[2];
    std::unique_ptr<QRhiRenderPassDescriptor> m_sheetPass;
    std::unique_ptr<QRhiShaderResourceBindings> m_fadeBindings[2];
    std::unique_ptr<QRhiShaderResourceBindings> m_veilBindings[2];
    std::unique_ptr<QRhiShaderResourceBindings> m_laidBindings[2];
    std::unique_ptr<QRhiBuffer> m_fadeUniforms;
    std::unique_ptr<QRhiBuffer> m_veilUniforms;
    std::unique_ptr<QRhiBuffer> m_laidUniforms;
    std::unique_ptr<QRhiSampler> m_smooth;
    std::unique_ptr<QRhiGraphicsPipeline> m_fade;
    std::unique_ptr<QRhiGraphicsPipeline> m_laid;
    std::unique_ptr<QRhiGraphicsPipeline> m_veil;
    QShader m_fadeFragment;
    QShader m_veilFragment;
    QSize m_sheetSize;
    int m_sheetReading = 0;
    bool m_sheetWiped = false;

    QShader m_quadVertex;
    QShader m_simFragment;
    QShader m_historyFragment;
    QShader m_lineVertex;
    QShader m_lineFragment;

    // Which of the two of each holds the answer from last frame.
    int m_reading = 0;

    // Which row of the record this frame's places go in. It walks the
    // column and wraps, so nothing is ever moved.
    int m_head = 0;

    int m_count = 0;
    int m_trail = 0;
    QSize m_paper;

    bool m_shared = false;
    bool m_uploaded = false;
    bool m_wiped = false;
    bool m_piecesWritten = false;

    QElapsedTimer m_since;

    // How far round the field's own slow clock has gone.
    qreal m_drifted = 0.0;

    // Everything the item said, taken once a frame while the two threads
    // are not running.
    qreal m_strength = 0.3;
    qreal m_lineWidth = 0.0011;
    qreal m_taper = 0.85;
    qreal m_fallOff = 1.0;
    qreal m_depth = 0.0;
    qreal m_emission = 0.55;
    qreal m_coherence = 0.9;
    qreal m_noiseScale = 14.0;
    qreal m_life = 3.0;
    qreal m_settle = 0.0;
    qreal m_clusterBreath = 0.0;
    bool m_added = true;
    qreal m_pinnedStepMs = 0.0;
    QString m_dumpStateTo;
    QString m_pendingDump;
    QRhiReadbackResult m_dumped;
    QString m_dumpTrailsTo;
    QString m_pendingTrails;
    QRhiReadbackResult m_trails;
    int m_trailsHead = 0;
    qreal m_burst = 0.0;
    qreal m_pulse = 0.0;
    qreal m_squeeze = 0.0;
    qreal m_stretch = 0.0;
    qreal m_gather = 0.0;
    qreal m_secondary = 0.0;
    qreal m_secondaryCount = 3.0;
    qreal m_secondaryEpoch = 0.0;
    bool m_heart = false;
    bool m_veiled = false;
    qreal m_brightness = 1.0;
    qreal m_flow = 0.0;
    qreal m_turbulence = 0.0;
    qreal m_detail = 0.0;
    qreal m_travelled = 0.0;
    QPointF m_core;

    QColor m_ink{Qt::white};
    QColor m_inkTo{Qt::white};
    bool m_gradient = false;

    qreal m_opacity = 1.0;
};

void InkRenderer::forgetTheSheet() {
    m_fade.reset();
    m_laid.reset();
    m_veil.reset();

    for (int which = 0; which < 2; ++which) {
        m_fadeBindings[which].reset();
        m_veilBindings[which].reset();
        m_laidBindings[which].reset();
        m_sheetTarget[which].reset();
        m_sheet[which].reset();
    }

    m_sheetPass.reset();
    m_sheetSize = {};
    m_sheetWiped = false;
}

void InkRenderer::forgetEverything() {
    forgetTheSheet();

    m_fadeUniforms.reset();
    m_veilUniforms.reset();
    m_laidUniforms.reset();
    m_smooth.reset();

    m_sim.reset();
    m_record.reset();
    m_lines.reset();

    for (int which = 0; which < 2; ++which) {
        m_simBindings[which].reset();
        m_recordBindings[which].reset();
        m_lineBindings[which].reset();

        m_stateTarget[which].reset();
        m_state[which].reset();

        m_historyTarget[which].reset();
        m_history[which].reset();
    }

    m_statePass.reset();
    m_historyPass.reset();

    m_pieces.reset();
    m_wholeTarget.reset();

    m_simUniforms.reset();
    m_historyUniforms.reset();
    m_lineUniforms.reset();

    m_exact.reset();

    m_shared = false;
    m_uploaded = false;
    m_wiped = false;
    m_piecesWritten = false;

    m_trail = 0;
    m_paper = {};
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
    m_trail = std::clamp(ink->trailLength(), InkItem::kShortestTrail, InkItem::kLongestTrail);

    m_strength = ink->strength();
    m_lineWidth = ink->lineWidth();
    m_taper = ink->taper();
    m_fallOff = ink->fallOff();
    m_depth = ink->depth();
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

    m_dumpTrailsTo = ink->dumpTrailsTo();
    if (!m_dumpTrailsTo.isEmpty()) {
        ink->setDumpTrailsTo(QString{});
    }

    m_burst = ink->burst();
    m_pulse = ink->pulse();
    m_squeeze = ink->squeeze();
    m_stretch = ink->stretch();
    m_gather = ink->gather();
    m_secondary = ink->secondary();
    m_secondaryCount = ink->secondaryCount();
    m_secondaryEpoch = ink->secondaryEpoch();
    m_heart = ink->heart();
    m_veiled = ink->veiled();
    m_brightness = ink->brightness();
    m_flow = ink->flow();
    m_turbulence = ink->turbulence();
    m_detail = ink->detail();
    m_travelled = ink->travelled();
    m_core = ink->core();

    m_ink = ink->color();
    m_inkTo = ink->colorTo();
    m_gradient = ink->gradient();

    m_opacity = ink->opacity();

    // Whether this device can keep a float texture is something only the
    // renderer knows, and the item is what QML asks. So it is said from
    // here — but not from this thread.
    //
    // This runs on the thread that draws, with the other one stopped. The
    // answer is read by a binding in QML, and sending it straight across
    // would have that binding, and everything it touches, run here. So it
    // is posted instead, and arrives on the thread that owns the item.
    // The cost is one frame of the still drawing before the simulation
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
        qCWarning(logInk) << "a pipeline would not build";
        delete pipeline;
        return nullptr;
    }

    return pipeline;
}

bool InkRenderer::buildShared() {
    m_quadVertex = loaded(QStringLiteral("ink_quad.vert"));
    m_simFragment = loaded(QStringLiteral("ink_sim.frag"));
    m_historyFragment = loaded(QStringLiteral("ink_history.frag"));
    m_lineVertex = loaded(QStringLiteral("ink_line.vert"));
    m_lineFragment = loaded(QStringLiteral("ink_line.frag"));
    m_fadeFragment = loaded(QStringLiteral("ink_fade.frag"));
    m_veilFragment = loaded(QStringLiteral("ink_veil.frag"));

    if (!m_quadVertex.isValid() || !m_simFragment.isValid() || !m_historyFragment.isValid() ||
        !m_lineVertex.isValid() || !m_lineFragment.isValid() || !m_fadeFragment.isValid() ||
        !m_veilFragment.isValid()) {
        qCWarning(logInk) << "one of the ink shaders is missing from the resources";
        return false;
    }

    // Nearest everywhere. Both of these textures are records rather than
    // pictures: one texel is one filament, and anything between two of
    // them is two filaments averaged, which is a place no filament is.
    m_exact.reset(m_rhi->newSampler(QRhiSampler::Nearest,
                                    QRhiSampler::Nearest,
                                    QRhiSampler::None,
                                    QRhiSampler::ClampToEdge,
                                    QRhiSampler::ClampToEdge));

    if (!m_exact->create()) {
        return false;
    }

    // The sheet is a picture, so it is read smoothly.
    m_smooth.reset(m_rhi->newSampler(QRhiSampler::Linear,
                                     QRhiSampler::Linear,
                                     QRhiSampler::None,
                                     QRhiSampler::ClampToEdge,
                                     QRhiSampler::ClampToEdge));

    if (!m_smooth->create()) {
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

    return makeUniforms(m_simUniforms, kSimBlock) &&
           makeUniforms(m_historyUniforms, kHistoryBlock) &&
           makeUniforms(m_lineUniforms, kLineBlock) && makeUniforms(m_laidUniforms, kLineBlock) &&
           makeUniforms(m_fadeUniforms, kFadeBlock) && makeUniforms(m_veilUniforms, kVeilBlock);
}

bool InkRenderer::buildState() {
    m_wiped = false;

    m_sim.reset();

    for (int which = 0; which < 2; ++which) {
        m_simBindings[which].reset();
        m_stateTarget[which].reset();
        m_state[which].reset();
    }

    m_statePass.reset();

    // One texel tall. See the step for why it is not a square.
    const QSize size(m_count, 1);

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

    return m_sim != nullptr;
}

bool InkRenderer::buildHistory() {
    m_wiped = false;
    m_piecesWritten = false;
    m_head = 0;

    m_record.reset();
    m_lines.reset();

    for (int which = 0; which < 2; ++which) {
        m_recordBindings[which].reset();
        m_lineBindings[which].reset();
        m_historyTarget[which].reset();
        m_history[which].reset();
    }

    m_historyPass.reset();

    const QSize size(m_count, m_trail);

    for (auto& texture : m_history) {
        texture.reset(m_rhi->newTexture(QRhiTexture::RGBA32F, size, 1, QRhiTexture::RenderTarget));
        if (!texture->create()) {
            return false;
        }
    }

    for (int which = 0; which < 2; ++which) {
        QRhiTextureRenderTargetDescription description({m_history[which].get()});
        m_historyTarget[which].reset(m_rhi->newTextureRenderTarget(description));

        if (which == 0) {
            m_historyPass.reset(m_historyTarget[0]->newCompatibleRenderPassDescriptor());
        }

        m_historyTarget[which]->setRenderPassDescriptor(m_historyPass.get());
        if (!m_historyTarget[which]->create()) {
            return false;
        }
    }

    // The record is read from one and written to the other, along with the
    // state the step has just written, so again a set for each way round.
    for (int which = 0; which < 2; ++which) {
        m_recordBindings[which].reset(m_rhi->newShaderResourceBindings());
        m_recordBindings[which]->setBindings(
            {QRhiShaderResourceBinding::uniformBuffer(
                 0, QRhiShaderResourceBinding::FragmentStage, m_historyUniforms.get()),
             QRhiShaderResourceBinding::sampledTexture(1,
                                                       QRhiShaderResourceBinding::FragmentStage,
                                                       m_history[which].get(),
                                                       m_exact.get()),
             QRhiShaderResourceBinding::sampledTexture(2,
                                                       QRhiShaderResourceBinding::FragmentStage,
                                                       m_state[1 - which].get(),
                                                       m_exact.get())});

        if (!m_recordBindings[which]->create()) {
            return false;
        }
    }

    // And the strands are drawn from whichever record was just written.
    for (int which = 0; which < 2; ++which) {
        m_lineBindings[which].reset(m_rhi->newShaderResourceBindings());
        m_lineBindings[which]->setBindings(
            {QRhiShaderResourceBinding::uniformBuffer(0,
                                                      QRhiShaderResourceBinding::VertexStage |
                                                          QRhiShaderResourceBinding::FragmentStage,
                                                      m_lineUniforms.get()),
             QRhiShaderResourceBinding::sampledTexture(1,
                                                       QRhiShaderResourceBinding::VertexStage,
                                                       m_history[which].get(),
                                                       m_exact.get())});

        if (!m_lineBindings[which]->create()) {
            return false;
        }
    }

    QRhiVertexInputLayout quadLayout;
    quadLayout.setBindings({QRhiVertexInputBinding(2 * sizeof(float))});
    quadLayout.setAttributes({QRhiVertexInputAttribute(0, 0, QRhiVertexInputAttribute::Float2, 0)});

    m_record.reset(makePipeline(m_quadVertex,
                                m_historyFragment,
                                quadLayout,
                                m_recordBindings[0].get(),
                                m_historyPass.get(),
                                QRhiGraphicsPipeline::One,
                                QRhiGraphicsPipeline::Zero,
                                false));

    if (m_record == nullptr) {
        return false;
    }

    // One quad per piece of trail, carrying nothing but which filament and
    // which piece. Where it goes is read out of the record as it is drawn,
    // so this is written once.
    const qint64 pieces = static_cast<qint64>(m_count) * std::max(m_trail - 1, 1);

    m_pieces.reset(
        m_rhi->newBuffer(QRhiBuffer::Immutable,
                         QRhiBuffer::VertexBuffer,
                         static_cast<quint32>(pieces * kVerticesPerPiece * 4 * sizeof(float))));

    return m_pieces->create();
}

bool InkRenderer::buildLines(QRhiRenderPassDescriptor* pass) {
    QRhiVertexInputLayout pieceLayout;
    pieceLayout.setBindings({QRhiVertexInputBinding(4 * sizeof(float))});
    pieceLayout.setAttributes(
        {QRhiVertexInputAttribute(0, 0, QRhiVertexInputAttribute::Float2, 0),
         QRhiVertexInputAttribute(0, 1, QRhiVertexInputAttribute::Float2, 2 * sizeof(float))});

    // Premultiplied colour over what is behind: a strand that carries no
    // opacity at all is added to the wallpaper, and one that carries its
    // own is laid over it. Low alpha each, so a dozen crossing strands
    // build up rather than blowing out to white.
    m_lines.reset(makePipeline(m_lineVertex,
                               m_lineFragment,
                               pieceLayout,
                               m_lineBindings[0].get(),
                               pass,
                               QRhiGraphicsPipeline::One,
                               QRhiGraphicsPipeline::OneMinusSrcAlpha,
                               true));

    return m_lines != nullptr;
}

bool InkRenderer::buildSheet(const QSize& size, QRhiRenderPassDescriptor* pass) {
    forgetTheSheet();

    // Half floats where the device has them: the sheet is cut by a little
    // every frame, and a little is lost in eight bits. Where there are none
    // eight bits still work, because the cut takes the last of it anyway.
    const QRhiTexture::Format format =
        m_rhi->isTextureFormatSupported(QRhiTexture::RGBA16F, QRhiTexture::RenderTarget)
            ? QRhiTexture::RGBA16F
            : QRhiTexture::RGBA8;

    for (auto& texture : m_sheet) {
        texture.reset(m_rhi->newTexture(format, size, 1, QRhiTexture::RenderTarget));
        if (!texture->create()) {
            return false;
        }
    }

    for (int which = 0; which < 2; ++which) {
        QRhiTextureRenderTargetDescription description({m_sheet[which].get()});
        m_sheetTarget[which].reset(m_rhi->newTextureRenderTarget(description));

        if (which == 0) {
            m_sheetPass.reset(m_sheetTarget[0]->newCompatibleRenderPassDescriptor());
        }

        m_sheetTarget[which]->setRenderPassDescriptor(m_sheetPass.get());
        if (!m_sheetTarget[which]->create()) {
            return false;
        }
    }

    for (int which = 0; which < 2; ++which) {
        // The fade reads one sheet and writes the other.
        m_fadeBindings[which].reset(m_rhi->newShaderResourceBindings());
        m_fadeBindings[which]->setBindings(
            {QRhiShaderResourceBinding::uniformBuffer(
                 0, QRhiShaderResourceBinding::FragmentStage, m_fadeUniforms.get()),
             QRhiShaderResourceBinding::sampledTexture(1,
                                                       QRhiShaderResourceBinding::FragmentStage,
                                                       m_sheet[which].get(),
                                                       m_smooth.get())});

        // The paper reads whichever was just written.
        m_veilBindings[which].reset(m_rhi->newShaderResourceBindings());
        m_veilBindings[which]->setBindings(
            {QRhiShaderResourceBinding::uniformBuffer(
                 0, QRhiShaderResourceBinding::FragmentStage, m_veilUniforms.get()),
             QRhiShaderResourceBinding::sampledTexture(1,
                                                       QRhiShaderResourceBinding::FragmentStage,
                                                       m_sheet[which].get(),
                                                       m_smooth.get())});

        // And the strands are laid on it from the record, the same way
        // they are drawn on the screen, with numbers of their own.
        m_laidBindings[which].reset(m_rhi->newShaderResourceBindings());
        m_laidBindings[which]->setBindings(
            {QRhiShaderResourceBinding::uniformBuffer(0,
                                                      QRhiShaderResourceBinding::VertexStage |
                                                          QRhiShaderResourceBinding::FragmentStage,
                                                      m_laidUniforms.get()),
             QRhiShaderResourceBinding::sampledTexture(1,
                                                       QRhiShaderResourceBinding::VertexStage,
                                                       m_history[which].get(),
                                                       m_exact.get())});

        if (!m_fadeBindings[which]->create() || !m_veilBindings[which]->create() ||
            !m_laidBindings[which]->create()) {
            return false;
        }
    }

    QRhiVertexInputLayout quadLayout;
    quadLayout.setBindings({QRhiVertexInputBinding(2 * sizeof(float))});
    quadLayout.setAttributes({QRhiVertexInputAttribute(0, 0, QRhiVertexInputAttribute::Float2, 0)});

    QRhiVertexInputLayout pieceLayout;
    pieceLayout.setBindings({QRhiVertexInputBinding(4 * sizeof(float))});
    pieceLayout.setAttributes(
        {QRhiVertexInputAttribute(0, 0, QRhiVertexInputAttribute::Float2, 0),
         QRhiVertexInputAttribute(0, 1, QRhiVertexInputAttribute::Float2, 2 * sizeof(float))});

    m_fade.reset(makePipeline(m_quadVertex,
                              m_fadeFragment,
                              quadLayout,
                              m_fadeBindings[0].get(),
                              m_sheetPass.get(),
                              QRhiGraphicsPipeline::One,
                              QRhiGraphicsPipeline::Zero,
                              false));

    // Added: ink laid on the sheet only ever adds to what is there.
    m_laid.reset(makePipeline(m_lineVertex,
                              m_lineFragment,
                              pieceLayout,
                              m_laidBindings[0].get(),
                              m_sheetPass.get(),
                              QRhiGraphicsPipeline::One,
                              QRhiGraphicsPipeline::One,
                              true));

    m_veil.reset(makePipeline(m_quadVertex,
                              m_veilFragment,
                              quadLayout,
                              m_veilBindings[0].get(),
                              pass,
                              QRhiGraphicsPipeline::One,
                              QRhiGraphicsPipeline::OneMinusSrcAlpha,
                              true));

    if (m_fade == nullptr || m_laid == nullptr || m_veil == nullptr) {
        return false;
    }

    m_sheetSize = size;
    m_sheetReading = 0;
    return true;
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
    // this needs. Whoever put this on screen draws the still ink.
    const bool able = m_rhi != nullptr && m_rhi->isTextureFormatSupported(
                                              QRhiTexture::RGBA32F, QRhiTexture::RenderTarget);

    if (!able || m_count <= 0 || m_trail < 2) {
        nothingToSee(cb);
        return;
    }

    if (!m_shared) {
        m_shared = buildShared();
        if (!m_shared) {
            qCWarning(logInk) << "nothing shared could be built";
            nothingToSee(cb);
            return;
        }
    }

    const QSize wanted = renderTarget()->pixelSize();
    if (wanted.isEmpty()) {
        nothingToSee(cb);
        return;
    }

    m_paper = wanted;

    const bool stateChanged = m_state[0] == nullptr || m_state[0]->pixelSize() != QSize(m_count, 1);

    if (stateChanged && !buildState()) {
        qCWarning(logInk) << "the state would not build for" << m_count << "filaments";
        nothingToSee(cb);
        return;
    }

    const bool historyChanged = m_history[0] == nullptr ||
                                m_history[0]->pixelSize() != QSize(m_count, m_trail) ||
                                stateChanged;

    if (historyChanged && !buildHistory()) {
        qCWarning(logInk) << "the record would not build at" << m_count << "by" << m_trail;
        nothingToSee(cb);
        return;
    }

    if ((m_lines == nullptr || historyChanged) &&
        !buildLines(renderTarget()->renderPassDescriptor())) {
        qCWarning(logInk) << "the strands would not build";
        nothingToSee(cb);
        return;
    }

    // The sheet a drop keeps its veils on, at a fraction of the paper.
    // Built again whenever the paper or the record is, because what is laid
    // on it is read out of the record.
    if (m_veiled) {
        const QSize sheetSize(std::max(1, wanted.width() / kSheetShrink),
                              std::max(1, wanted.height() / kSheetShrink));

        if ((m_sheet[0] == nullptr || m_sheetSize != sheetSize || historyChanged) &&
            !buildSheet(sheetSize, renderTarget()->renderPassDescriptor())) {
            qCWarning(logInk) << "the sheet would not build at" << sheetSize;
            forgetTheSheet();
            m_veiled = false;
        }
    } else if (m_sheet[0] != nullptr) {
        forgetTheSheet();
    }

    QRhiResourceUpdateBatch* updates = m_rhi->nextResourceUpdateBatch();

    if (!m_uploaded) {
        updates->uploadStaticBuffer(m_wholeTarget.get(), kWholeTarget);
        m_uploaded = true;
    }

    const int pieces = std::max(m_trail - 1, 1);

    if (!m_piecesWritten) {
        QByteArray written;
        written.resize(static_cast<qsizetype>(m_count) * pieces * kVerticesPerPiece * 4 *
                       sizeof(float));
        auto* at = reinterpret_cast<float*>(written.data());

        for (int filament = 0; filament < m_count; ++filament) {
            for (int piece = 0; piece < pieces; ++piece) {
                for (const auto& corner : kCorners) {
                    *at++ = static_cast<float>(filament);
                    *at++ = static_cast<float>(piece);
                    *at++ = corner[0];
                    *at++ = corner[1];
                }
            }
        }

        updates->uploadStaticBuffer(m_pieces.get(), written.constData());
        m_piecesWritten = true;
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

    m_drifted += (stepMs / 1000.0) * kFieldTurnsPerSecond;

    // Clip space counts one way and a texture counts the other on some
    // devices and not on others. The record and the strands both read a
    // texture at the place they are writing, so both have to be told. The
    // step does not, because the state is one texel tall and has no rows
    // to be upside down.
    const bool mirrored = m_rhi->isYUpInNDC() && !m_rhi->isYUpInFramebuffer();
    const float flip = mirrored ? 1.0F : 0.0F;

    const float aspect =
        m_paper.height() > 0 ? static_cast<float>(m_paper.width()) / m_paper.height() : 1.0F;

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
        put(block, 40, static_cast<float>(m_count));
        put(block, 44, aspect);
        put(block, 48, static_cast<float>(m_settle));
        put(block, 52, static_cast<float>(m_clusterBreath));
        put(block, 56, static_cast<float>(m_emission));
        put(block, 60, static_cast<float>(m_coherence));
        put(block, 64, static_cast<float>(m_noiseScale));
        put(block, 68, static_cast<float>(m_drifted));
        put(block, 72, static_cast<float>(m_pulse));
        put(block, 76, static_cast<float>(std::clamp<qreal>(m_squeeze, 0.0, 1.0)));
        put(block, 80, static_cast<float>(std::clamp<qreal>(m_stretch, 0.0, 1.0)));
        put(block, 84, static_cast<float>(std::clamp<qreal>(m_gather, 0.0, 1.0)));
        put(block, 88, static_cast<float>(std::clamp<qreal>(m_secondary, 0.0, 1.0)));
        put(block, 92, static_cast<float>(std::clamp<qreal>(m_secondaryCount, 0.0, 16.0)));
        put(block, 96, static_cast<float>(m_secondaryEpoch));
        put(block, 100, m_heart ? 1.0F : 0.0F);
        put(block, 104, m_veiled ? 1.0F : 0.0F);

        updates->updateDynamicBuffer(m_simUniforms.get(), 0, kSimBlock, block);
    }

    const int head = m_wiped ? (m_head + 1) % m_trail : 0;

    {
        char block[kHistoryBlock] = {};

        put(block, 0, static_cast<float>(m_count));
        put(block, 4, static_cast<float>(m_trail));
        put(block, 8, static_cast<float>(head));
        put(block, 12, static_cast<float>(std::clamp<qreal>(m_brightness, 0.0, 2.0)));
        put(block, 16, flip);

        updates->updateDynamicBuffer(m_historyUniforms.get(), 0, kHistoryBlock, block);
    }

    {
        char block[kLineBlock] = {};

        put(block, 0, static_cast<float>(m_count));
        put(block, 4, static_cast<float>(m_trail));
        put(block, 8, static_cast<float>(head));
        put(block, 12, static_cast<float>(m_lineWidth));

        // The opacity the scene asked for is carried here rather than in a
        // pass of its own: there is nothing laid over anything to fade,
        // only strands, and a fainter strand is a fainter strand.
        put(block, 16, static_cast<float>(m_strength * std::clamp<qreal>(m_opacity, 0.0, 1.0)));
        put(block, 20, aspect);
        put(block, 24, static_cast<float>(m_taper));
        put(block, 28, static_cast<float>(m_fallOff));
        put(block, 32, static_cast<float>(m_depth));
        put(block, 36, flip);

        put(block, 40, static_cast<float>(0.5 + m_core.x()));
        put(block, 44, static_cast<float>(0.5 + m_core.y()));

        put(block, 48, static_cast<float>(m_ink.redF()));
        put(block, 52, static_cast<float>(m_ink.greenF()));
        put(block, 56, static_cast<float>(m_ink.blueF()));
        put(block, 60, static_cast<float>(m_ink.alphaF()));

        put(block, 64, static_cast<float>(m_inkTo.redF()));
        put(block, 68, static_cast<float>(m_inkTo.greenF()));
        put(block, 72, static_cast<float>(m_inkTo.blueF()));
        put(block, 76, static_cast<float>(m_inkTo.alphaF()));

        put(block, 80, m_gradient ? 1.0F : 0.0F);
        put(block, 84, m_added ? 1.0F : 0.0F);
        put(block, 88, static_cast<float>(std::clamp<qreal>(m_pulse, 0.0, 1.0)));
        put(block, 92, 0.0F);
        put(block, 96, m_veiled ? 1.0F : 0.0F);
        put(block, 100, 1.0F / static_cast<float>(std::max(wanted.height(), 1)));
        // The bare filaments gather onto two strands rather than into a dot
        // or a heart; see the step.
        put(block, 104, (!m_heart && !m_veiled) ? static_cast<float>(std::clamp<qreal>(m_settle, 0.0, 1.0))
                                                : 0.0F);

        updates->updateDynamicBuffer(m_lineUniforms.get(), 0, kLineBlock, block);

        // The same strands laid on the sheet: only how much ink, and not
        // faded by the scene's opacity, which is put on with the sheet.
        if (m_veiled) {
            put(block, 16, static_cast<float>(m_strength) * kVeilLaid);
            put(block, 92, 1.0F);
            put(block, 100, 1.0F / static_cast<float>(std::max(m_sheetSize.height(), 1)));

            updates->updateDynamicBuffer(m_laidUniforms.get(), 0, kLineBlock, block);
        }
    }

    if (m_veiled) {
        char fade[kFadeBlock] = {};

        put(fade, 0, static_cast<float>(stepMs / 1000.0));
        put(fade, 4, flip);
        put(fade, 8, aspect);
        put(fade, 12, kVeilKeep);
        put(fade, 16, static_cast<float>(0.5 + m_core.x()));
        put(fade, 20, static_cast<float>(0.5 + m_core.y()));
        put(fade, 24, 1.0F / static_cast<float>(m_sheetSize.width()));
        put(fade, 28, 1.0F / static_cast<float>(m_sheetSize.height()));

        // The beat and the drop push the veils out; between them they
        // only drift.
        put(fade,
            32,
            kVeilSpread + static_cast<float>(0.5 * std::clamp<qreal>(m_burst, 0.0, 1.0) +
                                             0.4 * std::clamp<qreal>(m_stretch, 0.0, 1.0)));
        put(fade, 36, kVeilCut);
        put(fade, 40, static_cast<float>(std::clamp<qreal>(m_settle, 0.0, 1.0)));
        put(fade, 44, static_cast<float>(m_clusterBreath));
        put(fade, 48, m_heart ? 1.0F : 0.0F);

        // As tall as the resting shape the filaments gather into.
        put(fade, 52, m_heart ? kSpark * kRestingHeart : kSpark * kRestingDot);
        put(fade, 56, static_cast<float>(std::clamp<qreal>(m_pulse, 0.0, 1.0)));

        updates->updateDynamicBuffer(m_fadeUniforms.get(), 0, kFadeBlock, fade);

        char veil[kVeilBlock] = {};

        put(veil, 0, static_cast<float>(m_ink.redF()));
        put(veil, 4, static_cast<float>(m_ink.greenF()));
        put(veil, 8, static_cast<float>(m_ink.blueF()));
        put(veil, 12, static_cast<float>(m_ink.alphaF()));
        put(veil, 16, flip);
        put(veil, 20, m_added ? 1.0F : 0.0F);
        put(veil, 24, static_cast<float>(std::clamp<qreal>(m_opacity, 0.0, 1.0)));
        put(veil, 28, kVeilGain);

        updates->updateDynamicBuffer(m_veilUniforms.get(), 0, kVeilBlock, veil);
    }

    // Both states and both records start empty. A filament whose state is
    // all nought is one the step treats as never having been born, and a
    // place in the record with nothing in it is one no line is drawn to.
    if (!m_wiped) {
        for (auto& target : m_stateTarget) {
            cb->beginPass(target.get(), Qt::transparent, {1.0F, 0}, updates);
            updates = nullptr;
            cb->endPass();
        }

        for (auto& target : m_historyTarget) {
            cb->beginPass(target.get(), Qt::transparent, {1.0F, 0});
            cb->endPass();
        }

        m_wiped = true;
        updates = m_rhi->nextResourceUpdateBatch();
    }

    m_head = head;

    const int writing = 1 - m_reading;

    const QRhiCommandBuffer::VertexInput whole(m_wholeTarget.get(), 0);
    const QRhiCommandBuffer::VertexInput strands(m_pieces.get(), 0);

    // --- one step of the ink, read from one state and written to the other
    cb->beginPass(m_stateTarget[writing].get(), Qt::transparent, {1.0F, 0}, updates);
    cb->setGraphicsPipeline(m_sim.get());
    cb->setViewport({0.0F, 0.0F, static_cast<float>(m_count), 1.0F});
    cb->setShaderResources(m_simBindings[m_reading].get());
    cb->setVertexInput(0, 1, &whole);
    cb->draw(kVerticesPerPiece);
    cb->endPass();

    // The state and the record, written out when somebody asked for them.
    // Both are a frame behind: a read off the card only has anything in it
    // once the frame it was asked in has been submitted.
    writeTheState();
    writeTheTrails();

    if (!m_dumpStateTo.isEmpty()) {
        m_dumped = {};

        QRhiResourceUpdateBatch* batch = m_rhi->nextResourceUpdateBatch();
        batch->readBackTexture(QRhiReadbackDescription(m_state[writing].get()), &m_dumped);
        cb->resourceUpdate(batch);

        m_pendingDump = m_dumpStateTo;
        m_dumpStateTo.clear();
    }

    // --- where everything has been, with one row of it new
    cb->beginPass(m_historyTarget[writing].get(), Qt::transparent, {1.0F, 0});
    cb->setGraphicsPipeline(m_record.get());
    cb->setViewport({0.0F, 0.0F, static_cast<float>(m_count), static_cast<float>(m_trail)});
    cb->setShaderResources(m_recordBindings[m_reading].get());
    cb->setVertexInput(0, 1, &whole);
    cb->draw(kVerticesPerPiece);
    cb->endPass();

    const int sheetWriting = 1 - m_sheetReading;

    // --- a drop's veils: last frame's spread and faded, and this frame's
    // strands laid on top
    if (m_veiled) {
        if (!m_sheetWiped) {
            for (auto& target : m_sheetTarget) {
                cb->beginPass(target.get(), Qt::transparent, {1.0F, 0});
                cb->endPass();
            }

            m_sheetWiped = true;
        }

        const QRhiViewport sheetView(0.0F,
                                     0.0F,
                                     static_cast<float>(m_sheetSize.width()),
                                     static_cast<float>(m_sheetSize.height()));

        cb->beginPass(m_sheetTarget[sheetWriting].get(), Qt::transparent, {1.0F, 0});

        cb->setGraphicsPipeline(m_fade.get());
        cb->setViewport(sheetView);
        cb->setShaderResources(m_fadeBindings[m_sheetReading].get());
        cb->setVertexInput(0, 1, &whole);
        cb->draw(kVerticesPerPiece);

        cb->setGraphicsPipeline(m_laid.get());
        cb->setViewport(sheetView);
        cb->setShaderResources(m_laidBindings[writing].get());
        cb->setVertexInput(0, 1, &strands);
        cb->draw(static_cast<quint32>(m_count) * static_cast<quint32>(pieces) * kVerticesPerPiece);

        cb->endPass();
    }

    // --- and the strands, drawn through it onto clean paper
    cb->beginPass(renderTarget(), Qt::transparent, {1.0F, 0});

    if (m_veiled) {
        cb->setGraphicsPipeline(m_veil.get());
        cb->setViewport(
            {0.0F, 0.0F, static_cast<float>(wanted.width()), static_cast<float>(wanted.height())});
        cb->setShaderResources(m_veilBindings[sheetWriting].get());
        cb->setVertexInput(0, 1, &whole);
        cb->draw(kVerticesPerPiece);
    }

    cb->setGraphicsPipeline(m_lines.get());
    cb->setViewport(
        {0.0F, 0.0F, static_cast<float>(wanted.width()), static_cast<float>(wanted.height())});
    cb->setShaderResources(m_lineBindings[writing].get());
    cb->setVertexInput(0, 1, &strands);
    cb->draw(static_cast<quint32>(m_count) * static_cast<quint32>(pieces) * kVerticesPerPiece);
    cb->endPass();

    if (!m_dumpTrailsTo.isEmpty()) {
        m_trails = {};

        QRhiResourceUpdateBatch* batch = m_rhi->nextResourceUpdateBatch();
        batch->readBackTexture(QRhiReadbackDescription(m_history[writing].get()), &m_trails);
        cb->resourceUpdate(batch);

        m_pendingTrails = m_dumpTrailsTo;
        m_trailsHead = head;
        m_dumpTrailsTo.clear();
    }

    m_reading = writing;

    if (m_veiled) {
        m_sheetReading = sheetWriting;
    }
}

void InkRenderer::writeTheTrails() {
    if (m_pendingTrails.isEmpty() || m_trails.data.isEmpty()) {
        return;
    }

    // Plain text, newest place first down each filament's list, so that
    // whoever reads it does not have to know where the head was.
    QFile file(m_pendingTrails);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QByteArray written;
        written.reserve(m_count * m_trail * 24);
        written += "# filament piece x y joined brightness\n";

        const auto* values = reinterpret_cast<const float*>(m_trails.data.constData());

        for (int filament = 0; filament < m_count; ++filament) {
            for (int piece = 0; piece < m_trail; ++piece) {
                const int row = ((m_trailsHead - piece) % m_trail + m_trail) % m_trail;
                const float* at = values + (static_cast<qsizetype>(row) * m_count + filament) * 4;

                written += QByteArray::number(filament) + ' ' + QByteArray::number(piece) + ' ' +
                           QByteArray::number(at[0], 'g', 7) + ' ' +
                           QByteArray::number(at[1], 'g', 7) + ' ' +
                           QByteArray::number(at[2], 'g', 3) + ' ' +
                           QByteArray::number(at[3], 'g', 3) + '\n';
            }
        }

        file.write(written);
    }

    m_pendingTrails.clear();
    m_trails = {};
}

void InkRenderer::writeTheState() {
    if (m_pendingDump.isEmpty() || m_dumped.data.isEmpty()) {
        return;
    }

    // Floats, four to a filament, as they came off the card: red and green
    // are where it is, blue is how fast it is going. One filament a column,
    // drawn tall enough to be looked at.
    constexpr int kTall = 32;
    QImage picture(m_count, kTall, QImage::Format_RGBA8888);

    const auto* values = reinterpret_cast<const float*>(m_dumped.data.constData());
    for (int column = 0; column < m_count; ++column) {
        const float* at = values + static_cast<qsizetype>(column) * 4;

        const auto toByte = [](float value, float over) {
            return static_cast<int>(std::clamp<float>((value / over) * 255.0F, 0.0F, 255.0F));
        };

        const QColor was(toByte(at[0], 1.0F), toByte(at[1], 1.0F), toByte(std::abs(at[2]), 2.0F));

        for (int row = 0; row < kTall; ++row) {
            picture.setPixelColor(column, row, was);
        }
    }

    picture.save(m_pendingDump);
    m_pendingDump.clear();
    m_dumped = {};
}

// --- what the item carries -----------------------------------------------

InkItem::InkItem(QQuickItem* parent) : QQuickRhiItem(parent) {
    // The strands are drawn already carrying their own opacity, so the
    // scene blends them rather than drawing them over everything.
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

int InkItem::trailLength() const {
    return m_trailLength;
}

void InkItem::setTrailLength(int trailLength) {
    const int wanted = std::clamp(trailLength, kShortestTrail, kLongestTrail);
    if (m_trailLength == wanted) {
        return;
    }

    m_trailLength = wanted;
    emit shapeChanged();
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

qreal InkItem::lineWidth() const {
    return m_lineWidth;
}

void InkItem::setLineWidth(qreal lineWidth) {
    if (qFuzzyCompare(m_lineWidth, lineWidth)) {
        return;
    }

    m_lineWidth = lineWidth;
    emit lookChanged();
    update();
}

qreal InkItem::taper() const {
    return m_taper;
}

void InkItem::setTaper(qreal taper) {
    if (qFuzzyCompare(m_taper, taper)) {
        return;
    }

    m_taper = taper;
    emit lookChanged();
    update();
}

qreal InkItem::fallOff() const {
    return m_fallOff;
}

void InkItem::setFallOff(qreal fallOff) {
    if (qFuzzyCompare(m_fallOff, fallOff)) {
        return;
    }

    m_fallOff = fallOff;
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

void InkItem::setClusterBreath(qreal clusterBreath) {
    if (qFuzzyCompare(m_clusterBreath, clusterBreath)) {
        return;
    }

    m_clusterBreath = clusterBreath;
    emit movedChanged();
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

qreal InkItem::pulse() const {
    return m_pulse;
}

void InkItem::setPulse(qreal pulse) {
    if (qFuzzyCompare(m_pulse, pulse)) {
        return;
    }

    m_pulse = pulse;
    emit movedChanged();
    update();
}

qreal InkItem::squeeze() const {
    return m_squeeze;
}

void InkItem::setSqueeze(qreal squeeze) {
    if (qFuzzyCompare(m_squeeze, squeeze)) {
        return;
    }

    m_squeeze = squeeze;
    emit movedChanged();
    update();
}

qreal InkItem::stretch() const {
    return m_stretch;
}

void InkItem::setStretch(qreal stretch) {
    if (qFuzzyCompare(m_stretch, stretch)) {
        return;
    }

    m_stretch = stretch;
    emit movedChanged();
    update();
}

qreal InkItem::secondary() const {
    return m_secondary;
}

void InkItem::setSecondary(qreal secondary) {
    if (qFuzzyCompare(m_secondary, secondary)) {
        return;
    }

    m_secondary = secondary;
    emit movedChanged();
    update();
}

qreal InkItem::secondaryCount() const {
    return m_secondaryCount;
}

void InkItem::setSecondaryCount(qreal secondaryCount) {
    if (qFuzzyCompare(m_secondaryCount, secondaryCount)) {
        return;
    }

    m_secondaryCount = secondaryCount;
    emit movedChanged();
    update();
}

qreal InkItem::secondaryEpoch() const {
    return m_secondaryEpoch;
}

void InkItem::setSecondaryEpoch(qreal secondaryEpoch) {
    if (qFuzzyCompare(m_secondaryEpoch, secondaryEpoch)) {
        return;
    }

    m_secondaryEpoch = secondaryEpoch;
    emit movedChanged();
    update();
}

bool InkItem::heart() const {
    return m_heart;
}

void InkItem::setHeart(bool heart) {
    if (m_heart == heart) {
        return;
    }

    m_heart = heart;
    emit movedChanged();
    update();
}

bool InkItem::veiled() const {
    return m_veiled;
}

void InkItem::setVeiled(bool veiled) {
    if (m_veiled == veiled) {
        return;
    }

    m_veiled = veiled;
    emit lookChanged();
    update();
}

qreal InkItem::gather() const {
    return m_gather;
}

void InkItem::setGather(qreal gather) {
    if (qFuzzyCompare(m_gather, gather)) {
        return;
    }

    m_gather = gather;
    emit movedChanged();
    update();
}

qreal InkItem::brightness() const {
    return m_brightness;
}

void InkItem::setBrightness(qreal brightness) {
    if (qFuzzyCompare(m_brightness, brightness)) {
        return;
    }

    m_brightness = brightness;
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

void InkItem::setColorTo(const QColor& colorTo) {
    if (m_colorTo == colorTo) {
        return;
    }

    m_colorTo = colorTo;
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

QString InkItem::dumpTrailsTo() const {
    return m_dumpTrailsTo;
}

void InkItem::setDumpTrailsTo(const QString& dumpTrailsTo) {
    if (m_dumpTrailsTo == dumpTrailsTo) {
        return;
    }

    m_dumpTrailsTo = dumpTrailsTo;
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

QString InkItem::dumpStateTo() const {
    return m_dumpStateTo;
}

void InkItem::setDumpStateTo(const QString& dumpStateTo) {
    if (m_dumpStateTo == dumpStateTo) {
        return;
    }

    m_dumpStateTo = dumpStateTo;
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
