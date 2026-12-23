#include "view/shadertoy_item.h"

#include "view/shadertoy_source.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QLoggingCategory>
#include <QMetaObject>
#include <QPainter>
#include <QPointer>
#include <QQuickWindow>
#include <QThreadPool>
#include <QtMath>
#include <QTime>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

#include <rhi/qrhi.h>

namespace lw::view {
namespace {

Q_LOGGING_CATEGORY(logShadertoy, "lw.view.shadertoy")

// One triangle that covers the whole target.
constexpr float kCovering[3][2] = {{-1.0F, -1.0F}, {3.0F, -1.0F}, {-1.0F, 3.0F}};

// What a frame rate and a sample rate are said to be. Shadertoy reports
// what the browser measured; the scene is drawn at the display's rate and
// the sound analysed at 48 kHz.
constexpr float kFrameRate = 60.0F;
constexpr float kSampleRate = 48000.0F;

// The fewest pixels a Buffer A has either way.
constexpr int kLeastBuffer = 48;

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

void putInt(char* block, int at, qint32 value) {
    std::memcpy(block + at, &value, sizeof(qint32));
}

// One pass: a shader drawn into a target, reading channels.
//
// The last is the picture, drawn onto the item. Any before it is a buffer,
// drawn into a texture of its own that the passes after it read. Shadertoy
// has four, Buffer A to D; Buffer A is the one there is so far, and the
// rest would be more of these.
struct Pass {
    std::unique_ptr<QRhiShaderResourceBindings> bindings;
    std::unique_ptr<QRhiGraphicsPipeline> pipeline;
    QRhiRenderPassDescriptor* builtFor = nullptr;
    QShader fragment;

    // Each pass has its own numbers: its own resolution, its own channels.
    std::unique_ptr<QRhiBuffer> uniforms;

    // A buffer's own picture, and what draws into it.
    bool buffer = false;
    std::unique_ptr<QRhiTexture> texture;
    std::unique_ptr<QRhiTextureRenderTarget> target;
    std::unique_ptr<QRhiRenderPassDescriptor> descriptor;

    // What the buffer drew last frame, for a buffer that reads itself as
    // iChannel1 -- the way a Shadertoy buffer keeps state from one frame to
    // the next: points that have drifted, a surface that has moved. Made only
    // for a buffer that asks for it, and copied into before each frame.
    std::unique_ptr<QRhiTexture> previous;
    bool previousCleared = false;

    // The device turned this shader down once. It will again, so it is not
    // asked every frame, and the log is not filled with it; a new shader
    // makes a new pass.
    bool refused = false;
};

using Channels = std::array<QRhiTexture*, shadertoy::kChannels>;

class ShadertoyRenderer final : public QQuickRhiItemRenderer {
public:
    void initialize(QRhiCommandBuffer* cb) override;
    void synchronize(QQuickRhiItem* item) override;
    void render(QRhiCommandBuffer* cb) override;

private:
    void forgetEverything();
    [[nodiscard]] bool buildShared();
    void bake();
    [[nodiscard]] shadertoy::Device device() const;
    [[nodiscard]] bool sizeBuffer(Pass& pass, const QSize& size);
    [[nodiscard]] bool buildPass(Pass& pass, QRhiRenderPassDescriptor* target, const Channels& channels);
    void writeNumbers(QRhiResourceUpdateBatch* updates,
                      Pass& pass,
                      const QSize& size,
                      const Channels& channels);
    void draw(QRhiCommandBuffer* cb, Pass& pass, const QSize& size);
    void tell(const QString& error);

    // The particles' points: a picture the size of the screen's that every
    // particle in Buffer A adds one point of light to, each frame, for the
    // picture pass to read as iChannel0.
    void forgetPoints();
    [[nodiscard]] QRhiTexture::Format bufferFormat() const {
        return m_particles > 0 ? m_particleFormat : m_bufferFormat;
    }
    [[nodiscard]] bool sizePoints(const QSize& size);
    [[nodiscard]] bool buildPoints(QRhiTexture* particles);

    QRhi* m_rhi = nullptr;
    QPointer<ShadertoyItem> m_item;

    QShader m_vertex;
    std::unique_ptr<QRhiBuffer> m_covering;
    std::unique_ptr<QRhiTexture> m_sound;
    std::unique_ptr<QRhiTexture> m_black;
    std::unique_ptr<QRhiSampler> m_sampler;
    QRhiTexture::Format m_soundFormat = QRhiTexture::RGBA8;
    QRhiTexture::Format m_bufferFormat = QRhiTexture::RGBA8;
    QRhiTexture::Format m_particleFormat = QRhiTexture::RGBA8;
    bool m_sharedBuilt = false;
    bool m_sharedFailed = false;
    bool m_coveringUploaded = false;
    bool m_blackUploaded = false;

    std::vector<Pass> m_passes;

    QByteArray m_code;
    QByteArray m_bufferCode;
    bool m_bufferReadsItself = false;
    int m_codeVersion = -1;
    int m_bakedVersion = -1;

    float m_time = 0.0F;
    float m_timeDelta = 0.0F;
    int m_frame = 0;
    bool m_additive = false;
    bool m_seeThrough = false;
    QColor m_tint = Qt::white;
    float m_glow = 0.35F;
    bool m_showCover = true;
    QVector3D m_place;
    QVector3D m_surroundings;
    qreal m_renderScale = 1.0;
    QList<float> m_audio;

    // How many particles across Buffer A, and down it; none, for a Buffer A
    // that is a picture.
    int m_particles = 0;

    // Whether they are dots of a size of their own rather than a pixel each.
    bool m_dots = false;
    QShader m_pointsVertex;
    QShader m_pointsFragment;
    QShader m_dotsVertex;
    QShader m_dotsFragment;
    std::unique_ptr<QRhiTexture> m_points;
    std::unique_ptr<QRhiTextureRenderTarget> m_pointsTarget;
    std::unique_ptr<QRhiRenderPassDescriptor> m_pointsDescriptor;
    std::unique_ptr<QRhiBuffer> m_pointsUniforms;
    std::unique_ptr<QRhiShaderResourceBindings> m_pointsBindings;
    std::unique_ptr<QRhiGraphicsPipeline> m_pointsPipeline;
    QRhiTexture* m_pointsReadFrom = nullptr;
    bool m_pointsRefused = false;

    // How many particles make one line; none, for particles apart.
    int m_strand = 0;
    QShader m_strandsVertex;
    QShader m_strandsFragment;

    // The wallpaper, for iChannel2, and what reads it: smoothly between its
    // smaller pictures too, and folded back at its edges.
    QImage m_wallpaperImage;
    int m_wallpaperVersion = -1;
    bool m_wallpaperUploaded = false;
    std::unique_ptr<QRhiTexture> m_wallpaper;
    std::unique_ptr<QRhiSampler> m_wallpaperSampler;

    [[nodiscard]] QRhiTexture* wallpaperTexture();

    // Whatever any pass was bound to has to be bound again.
    void unbindPasses();

    // The cover, for iChannel3.
    QImage m_artworkImage;
    int m_artworkVersion = -1;
    bool m_artworkUploaded = false;
    std::unique_ptr<QRhiTexture> m_artwork;

    [[nodiscard]] QRhiTexture* artworkTexture();
};


void ShadertoyRenderer::initialize(QRhiCommandBuffer* cb) {
    Q_UNUSED(cb)

    if (m_rhi != rhi()) {
        forgetEverything();
        m_rhi = rhi();
    }
}

void ShadertoyRenderer::forgetEverything() {
    forgetPoints();
    m_artwork.reset();
    m_artworkUploaded = false;
    m_wallpaper.reset();
    m_wallpaperUploaded = false;
    m_wallpaperSampler.reset();
    m_passes.clear();
    m_covering.reset();
    m_sound.reset();
    m_black.reset();
    m_sampler.reset();
    m_sharedBuilt = false;
    m_sharedFailed = false;
    m_coveringUploaded = false;
    m_blackUploaded = false;
    m_bakedVersion = -1;
}

void ShadertoyRenderer::synchronize(QQuickRhiItem* item) {
    auto* toy = static_cast<ShadertoyItem*>(item);
    m_item = toy;

    if (toy->codeVersion() != m_codeVersion) {
        m_codeVersion = toy->codeVersion();
        m_code = toy->code();
        m_bufferCode = toy->bufferCode();
        // A buffer that reads iChannel1 reads itself, as it would on
        // Shadertoy with its own buffer put in that channel.
        m_bufferReadsItself = m_bufferCode.contains("iChannel1");
        m_particles = toy->particles();
        m_dots = toy->dots();
        m_strand = toy->strand();

        // Points and dots are drawn by different shaders, so what was made
        // for the one is no use to the other.
        m_pointsPipeline.reset();
        m_pointsReadFrom = nullptr;
        m_pointsRefused = false;
    }

    if (toy->artworkVersion() != m_artworkVersion) {
        m_artworkVersion = toy->artworkVersion();
        m_artworkImage = toy->artworkImage();
        m_artworkUploaded = false;
    }

    if (toy->wallpaperVersion() != m_wallpaperVersion) {
        m_wallpaperVersion = toy->wallpaperVersion();
        m_wallpaperImage = toy->wallpaperImage();
        m_wallpaperUploaded = false;
    }

    m_time = static_cast<float>(toy->time());
    m_timeDelta = static_cast<float>(toy->timeDelta());
    m_frame = toy->frameCount();
    m_additive = toy->additive();
    m_seeThrough = toy->seeThrough();
    m_tint = toy->tint();
    m_glow = static_cast<float>(toy->glow());
    m_showCover = toy->showCover();
    m_place = toy->place();
    m_surroundings = toy->surroundings();
    m_renderScale = toy->renderScale();
    m_audio = toy->audio();
}

void ShadertoyRenderer::tell(const QString& error) {
    if (!error.isEmpty()) {
        qCWarning(logShadertoy).noquote() << error;
    }

    if (m_item) {
        QMetaObject::invokeMethod(
            m_item.data(), "setError", Qt::QueuedConnection, Q_ARG(QString, error));
    }
}

bool ShadertoyRenderer::buildShared() {
    if (m_sharedBuilt) {
        return true;
    }
    if (m_sharedFailed) {
        return false;
    }

    m_vertex = loaded(QStringLiteral("shadertoy.vert"));

    m_covering.reset(
        m_rhi->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof(kCovering)));

    // One byte a value where the device has single-channel textures, which
    // is every one that matters; four otherwise, all the same.
    m_soundFormat = m_rhi->isTextureFormatSupported(QRhiTexture::R8) ? QRhiTexture::R8
                                                                      : QRhiTexture::RGBA8;
    m_sound.reset(m_rhi->newTexture(m_soundFormat, QSize(ShadertoyItem::kAudioWidth, 2)));
    m_black.reset(m_rhi->newTexture(QRhiTexture::RGBA8, QSize(1, 1)));

    // Buffers keep numbers past one and below nothing, as Shadertoy's do: a
    // pass that adds light up over several frames, or a blur of something
    // brighter than white, needs them. Eight bits where that cannot be had.
    m_bufferFormat = m_rhi->isTextureFormatSupported(QRhiTexture::RGBA16F) ? QRhiTexture::RGBA16F
                                                                            : QRhiTexture::RGBA8;

    // A particle's place needs every bit of a full float: in half of one, a
    // place near the right of the screen moves in steps of a pixel or so,
    // and a particle going slower than that does not move at all.
    m_particleFormat = m_rhi->isTextureFormatSupported(QRhiTexture::RGBA32F) ? QRhiTexture::RGBA32F
                                                                              : m_bufferFormat;
    m_pointsVertex = loaded(QStringLiteral("shadertoy_points.vert"));
    m_pointsFragment = loaded(QStringLiteral("shadertoy_points.frag"));
    m_dotsVertex = loaded(QStringLiteral("shadertoy_dots.vert"));
    m_dotsFragment = loaded(QStringLiteral("shadertoy_dots.frag"));
    m_strandsVertex = loaded(QStringLiteral("shadertoy_strands.vert"));
    m_strandsFragment = loaded(QStringLiteral("shadertoy_strands.frag"));

    // Read smoothly and never wrapped, as Shadertoy reads its sound and,
    // by default, its buffers.
    m_sampler.reset(m_rhi->newSampler(QRhiSampler::Linear,
                                      QRhiSampler::Linear,
                                      QRhiSampler::None,
                                      QRhiSampler::ClampToEdge,
                                      QRhiSampler::ClampToEdge));

    m_wallpaperSampler.reset(m_rhi->newSampler(QRhiSampler::Linear,
                                               QRhiSampler::Linear,
                                               QRhiSampler::Linear,
                                               QRhiSampler::Mirror,
                                               QRhiSampler::Mirror));

    if (!m_vertex.isValid() || !m_covering->create() || !m_sound->create() ||
        !m_black->create() || !m_sampler->create() || !m_wallpaperSampler->create()) {
        m_sharedFailed = true;
        tell(QStringLiteral("the graphics device would not give what a shader needs"));
        return false;
    }

    m_sharedBuilt = true;
    return true;
}

// The one graphics device this window draws with: the shader is baked for
// it alone.
shadertoy::Device ShadertoyRenderer::device() const {
    switch (m_rhi == nullptr ? QRhi::Null : m_rhi->backend()) {
    case QRhi::D3D11:
    case QRhi::D3D12:
        return shadertoy::Device::Direct3D;
    case QRhi::Vulkan:
        return shadertoy::Device::Vulkan;
    case QRhi::OpenGLES2:
        return shadertoy::Device::OpenGL;
    case QRhi::Metal:
        return shadertoy::Device::Metal;
    default:
        return shadertoy::Device::Any;
    }
}

void ShadertoyRenderer::bake() {
    m_bakedVersion = m_codeVersion;
    forgetPoints();
    m_passes.clear();

    if (m_code.isEmpty()) {
        // Nothing to draw, and the item already knows why.
        return;
    }

    std::vector<Pass> passes;

    if (!m_bufferCode.isEmpty()) {
        const shadertoy::Baked baked = shadertoy::baked(shadertoy::wrapped(m_bufferCode), device());
        if (!baked.shader.isValid()) {
            tell(QStringLiteral("Buffer A: %1").arg(baked.error));
            return;
        }

        Pass buffer;
        buffer.buffer = true;
        buffer.fragment = baked.shader;
        passes.push_back(std::move(buffer));
    }

    const shadertoy::Baked baked = shadertoy::baked(shadertoy::wrapped(m_code), device());
    if (!baked.shader.isValid()) {
        tell(baked.error);
        return;
    }

    Pass image;
    image.fragment = baked.shader;
    passes.push_back(std::move(image));

    for (Pass& pass : passes) {
        pass.uniforms.reset(m_rhi->newBuffer(
            QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, shadertoy::kUniformBytes));
        if (!pass.uniforms->create()) {
            tell(QStringLiteral("the graphics device would not give what a shader needs"));
            return;
        }
    }

    m_passes = std::move(passes);
    tell(QString{});
}

bool ShadertoyRenderer::sizeBuffer(Pass& pass, const QSize& size) {
    if (pass.texture && pass.texture->pixelSize() == size) {
        return true;
    }

    // A new picture: whatever drew into the old one, or read it, has to be
    // made again for the new.
    for (Pass& any : m_passes) {
        any.pipeline.reset();
        any.bindings.reset();
        any.builtFor = nullptr;
    }
    m_pointsPipeline.reset();
    m_pointsBindings.reset();
    m_pointsReadFrom = nullptr;
    pass.target.reset();
    pass.descriptor.reset();
    pass.previous.reset();
    pass.previousCleared = false;

    // Copied from, too, where the buffer reads what it drew last.
    const QRhiTexture::Flags flags =
        m_bufferReadsItself ? QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource
                            : QRhiTexture::Flags(QRhiTexture::RenderTarget);
    pass.texture.reset(m_rhi->newTexture(bufferFormat(), size, 1, flags));
    if (!pass.texture->create()) {
        pass.texture.reset();
        tell(QStringLiteral("Buffer A: the graphics device would not give a picture to draw into"));
        return false;
    }

    pass.target.reset(m_rhi->newTextureRenderTarget({pass.texture.get()}));
    pass.descriptor.reset(pass.target->newCompatibleRenderPassDescriptor());
    pass.target->setRenderPassDescriptor(pass.descriptor.get());
    if (!pass.target->create()) {
        tell(QStringLiteral("Buffer A: the graphics device would not draw into a picture"));
        return false;
    }

    if (m_bufferReadsItself) {
        pass.previous.reset(m_rhi->newTexture(bufferFormat(), size));
        if (!pass.previous->create()) {
            pass.previous.reset();
            tell(QStringLiteral("Buffer A: the graphics device would not keep its last picture"));
            return false;
        }
    }

    return true;
}

bool ShadertoyRenderer::buildPass(Pass& pass,
                                  QRhiRenderPassDescriptor* target,
                                  const Channels& channels) {
    if (pass.refused) {
        return false;
    }
    if (pass.pipeline && pass.builtFor != nullptr &&
        (pass.builtFor == target || pass.builtFor->isCompatible(target))) {
        return true;
    }

    pass.pipeline.reset();
    pass.bindings.reset(m_rhi->newShaderResourceBindings());

    const auto fragment = QRhiShaderResourceBinding::FragmentStage;
    pass.bindings->setBindings({
        QRhiShaderResourceBinding::uniformBuffer(0, fragment, pass.uniforms.get()),
        QRhiShaderResourceBinding::sampledTexture(1, fragment, channels[0], m_sampler.get()),
        QRhiShaderResourceBinding::sampledTexture(2, fragment, channels[1], m_sampler.get()),
        QRhiShaderResourceBinding::sampledTexture(
            3, fragment, channels[2],
            channels[2] == m_wallpaper.get() ? m_wallpaperSampler.get() : m_sampler.get()),
        QRhiShaderResourceBinding::sampledTexture(4, fragment, channels[3], m_sampler.get()),
    });
    if (!pass.bindings->create()) {
        tell(QStringLiteral("the shader's inputs could not be bound"));
        return false;
    }

    QRhiVertexInputLayout layout;
    layout.setBindings({{2 * sizeof(float)}});
    layout.setAttributes({{0, 0, QRhiVertexInputAttribute::Float2, 0}});

    auto* pipeline = m_rhi->newGraphicsPipeline();
    pipeline->setShaderStages(
        {{QRhiShaderStage::Vertex, m_vertex}, {QRhiShaderStage::Fragment, pass.fragment}});
    pipeline->setVertexInputLayout(layout);
    pipeline->setShaderResourceBindings(pass.bindings.get());
    pipeline->setRenderPassDescriptor(target);
    pipeline->setTopology(QRhiGraphicsPipeline::Triangles);
    pipeline->setCullMode(QRhiGraphicsPipeline::None);
    pipeline->setDepthTest(false);
    pipeline->setDepthWrite(false);

    if (!pipeline->create()) {
        delete pipeline;
        pass.refused = true;
        tell(pass.buffer
                 ? QStringLiteral("Buffer A built, but the graphics device would not draw it")
                 : QStringLiteral("the shader built, but the graphics device would not draw it"));
        return false;
    }

    pass.pipeline.reset(pipeline);
    pass.builtFor = target;
    return true;
}

void ShadertoyRenderer::writeNumbers(QRhiResourceUpdateBatch* updates,
                                     Pass& pass,
                                     const QSize& size,
                                     const Channels& channels) {
    std::array<char, shadertoy::kUniformBytes> block{};
    char* data = block.data();

    put(data, shadertoy::kResolutionAt, static_cast<float>(size.width()));
    put(data, shadertoy::kResolutionAt + 4, static_cast<float>(size.height()));
    put(data, shadertoy::kResolutionAt + 8, 1.0F);
    put(data, shadertoy::kTimeAt, m_time);
    put(data, shadertoy::kTimeDeltaAt, m_timeDelta);
    putInt(data, shadertoy::kFrameAt, m_frame);
    put(data, shadertoy::kFrameRateAt, kFrameRate);
    put(data, shadertoy::kSampleRateAt, kSampleRate);

    const QDateTime now = QDateTime::currentDateTime();
    put(data, shadertoy::kDateAt, static_cast<float>(now.date().year()));
    put(data, shadertoy::kDateAt + 4, static_cast<float>(now.date().month() - 1));
    put(data, shadertoy::kDateAt + 8, static_cast<float>(now.date().day()));
    put(data, shadertoy::kDateAt + 12, static_cast<float>(now.time().msecsSinceStartOfDay()) / 1000.0F);

    for (int channel = 0; channel < shadertoy::kChannels; ++channel) {
        const QSize read = channels[channel]->pixelSize();
        const int at = shadertoy::kChannelResolutionAt + 16 * channel;
        put(data, at, static_cast<float>(read.width()));
        put(data, at + 4, static_cast<float>(read.height()));
        put(data, at + 8, 1.0F);
        put(data, shadertoy::kChannelTimeAt + 16 * channel, m_time);
    }

    // Shadertoy counts pixels up from the bottom, as OpenGL does. The
    // picture on the item is turned over where the device counts down. A
    // buffer is not: it is kept the way the device keeps any picture, and
    // read back the same way, so a pass reading it at (0, 0) finds what
    // the buffer drew at (0, 0), on every device.
    const bool turned = !pass.buffer && !m_rhi->isYUpInFramebuffer();
    put(data, shadertoy::kFlipAt, turned ? 1.0F : 0.0F);
    put(data, shadertoy::kAdditiveAt, !pass.buffer && m_additive ? 1.0F : 0.0F);
    put(data, shadertoy::kBufferAt, pass.buffer ? 1.0F : 0.0F);
    put(data, shadertoy::kSeeThroughAt, !pass.buffer && m_seeThrough ? 1.0F : 0.0F);

    // The drums, after the two rows of sound, where the clock puts them.
    const qsizetype drumsFrom = 2 * static_cast<qsizetype>(ShadertoyItem::kAudioWidth);
    for (int drum = 0; drum < 4; ++drum) {
        const qsizetype at = drumsFrom + drum;
        put(data, shadertoy::kDrumsAt + 4 * drum, at < m_audio.size() ? m_audio.at(at) : 0.0F);
    }

    put(data, shadertoy::kTintAt, static_cast<float>(m_tint.redF()));
    put(data, shadertoy::kTintAt + 4, static_cast<float>(m_tint.greenF()));
    put(data, shadertoy::kTintAt + 8, static_cast<float>(m_tint.blueF()));
    put(data, shadertoy::kTintAt + 12, m_glow);
    put(data, shadertoy::kOptionsAt, m_showCover ? 1.0F : 0.0F);
    put(data, shadertoy::kOptionsAt + 4, m_place.x());
    put(data, shadertoy::kOptionsAt + 8, m_place.y());
    put(data, shadertoy::kOptionsAt + 12, m_place.z());
    put(data, shadertoy::kSceneAt, m_surroundings.x());
    put(data, shadertoy::kSceneAt + 4, m_surroundings.y());
    put(data, shadertoy::kSceneAt + 8, m_surroundings.z());

    updates->updateDynamicBuffer(pass.uniforms.get(), 0, shadertoy::kUniformBytes, data);
}

void ShadertoyRenderer::unbindPasses() {
    for (Pass& any : m_passes) {
        any.pipeline.reset();
        any.bindings.reset();
        any.builtFor = nullptr;
    }
}

QRhiTexture* ShadertoyRenderer::wallpaperTexture() {
    if (m_wallpaperImage.isNull()) {
        if (m_wallpaper) {
            unbindPasses();
            m_wallpaper.reset();
        }
        return m_black.get();
    }

    const QSize size = m_wallpaperImage.size();
    if (!m_wallpaper || m_wallpaper->pixelSize() != size) {
        unbindPasses();
        m_wallpaper.reset(m_rhi->newTexture(QRhiTexture::RGBA8, size, 1,
                                            QRhiTexture::MipMapped | QRhiTexture::UsedWithGenerateMips));
        if (!m_wallpaper->create()) {
            m_wallpaper.reset();
            return m_black.get();
        }
        m_wallpaperUploaded = false;
    }

    return m_wallpaper.get();
}

QRhiTexture* ShadertoyRenderer::artworkTexture() {
    if (m_artworkImage.isNull()) {
        // The cover has gone: whatever was bound to the last one is bound
        // to black again.
        if (m_artwork) {
            unbindPasses();
            m_artwork.reset();
        }
        return m_black.get();
    }

    const QSize size = m_artworkImage.size();
    if (!m_artwork || m_artwork->pixelSize() != size) {
        // Whatever reads it has to be bound to the new one.
        unbindPasses();
        m_artwork.reset(m_rhi->newTexture(QRhiTexture::RGBA8, size));
        if (!m_artwork->create()) {
            m_artwork.reset();
            return m_black.get();
        }
        m_artworkUploaded = false;
    }

    return m_artwork.get();
}

void ShadertoyRenderer::forgetPoints() {
    m_pointsPipeline.reset();
    m_pointsBindings.reset();
    m_pointsTarget.reset();
    m_pointsDescriptor.reset();
    m_points.reset();
    m_pointsUniforms.reset();
    m_pointsReadFrom = nullptr;
    m_pointsRefused = false;
}

bool ShadertoyRenderer::sizePoints(const QSize& size) {
    if (m_points && m_points->pixelSize() == size) {
        return true;
    }

    // A new picture: every pass that reads it has to be bound to it again.
    for (Pass& any : m_passes) {
        any.pipeline.reset();
        any.bindings.reset();
        any.builtFor = nullptr;
    }
    m_pointsPipeline.reset();
    m_pointsBindings.reset();
    m_pointsTarget.reset();
    m_pointsDescriptor.reset();

    m_points.reset(m_rhi->newTexture(m_bufferFormat, size, 1, QRhiTexture::RenderTarget));
    if (!m_points->create()) {
        m_points.reset();
        tell(QStringLiteral("particles: the graphics device would not give a picture to draw into"));
        return false;
    }

    m_pointsTarget.reset(m_rhi->newTextureRenderTarget({m_points.get()}));
    m_pointsDescriptor.reset(m_pointsTarget->newCompatibleRenderPassDescriptor());
    m_pointsTarget->setRenderPassDescriptor(m_pointsDescriptor.get());
    if (!m_pointsTarget->create()) {
        tell(QStringLiteral("particles: the graphics device would not draw into a picture"));
        return false;
    }

    return true;
}

bool ShadertoyRenderer::buildPoints(QRhiTexture* particles) {
    if (m_pointsRefused) {
        return false;
    }
    if (m_pointsPipeline && m_pointsReadFrom == particles) {
        return true;
    }

    const bool lines = m_strand > 0;
    const QShader& drawnBy = lines ? m_strandsVertex : m_dots ? m_dotsVertex : m_pointsVertex;
    const QShader& colouredBy = lines ? m_strandsFragment : m_dots ? m_dotsFragment : m_pointsFragment;
    if (!drawnBy.isValid() || !colouredBy.isValid()) {
        m_pointsRefused = true;
        tell(QStringLiteral("particles: this build has no shaders to draw them with"));
        return false;
    }

    if (!m_pointsUniforms) {
        m_pointsUniforms.reset(
            m_rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 8 * sizeof(float)));
        if (!m_pointsUniforms->create()) {
            m_pointsUniforms.reset();
            tell(QStringLiteral("particles: the graphics device would not give what they need"));
            return false;
        }
    }

    m_pointsPipeline.reset();
    m_pointsBindings.reset(m_rhi->newShaderResourceBindings());
    const auto vertex = QRhiShaderResourceBinding::VertexStage;
    m_pointsBindings->setBindings({
        QRhiShaderResourceBinding::uniformBuffer(0, vertex, m_pointsUniforms.get()),
        QRhiShaderResourceBinding::sampledTexture(1, vertex, particles, m_sampler.get()),
    });
    if (!m_pointsBindings->create()) {
        tell(QStringLiteral("particles: their inputs could not be bound"));
        return false;
    }

    // Added up: where many particles land on one pixel, it is that many
    // times as bright, which is what draws the currents.
    QRhiGraphicsPipeline::TargetBlend add;
    add.enable = true;
    add.srcColor = QRhiGraphicsPipeline::One;
    add.dstColor = QRhiGraphicsPipeline::One;
    add.srcAlpha = QRhiGraphicsPipeline::One;
    add.dstAlpha = QRhiGraphicsPipeline::One;
    if (lines) {
        // The most of any line there, but for how thick they lie, which is
        // added up: see shadertoy_strands.frag.
        add.opColor = QRhiGraphicsPipeline::Max;
    }

    auto* pipeline = m_rhi->newGraphicsPipeline();
    pipeline->setShaderStages({{QRhiShaderStage::Vertex, drawnBy},
                               {QRhiShaderStage::Fragment, colouredBy}});
    pipeline->setVertexInputLayout(QRhiVertexInputLayout{});
    pipeline->setShaderResourceBindings(m_pointsBindings.get());
    pipeline->setRenderPassDescriptor(m_pointsDescriptor.get());
    pipeline->setTopology(lines || m_dots ? QRhiGraphicsPipeline::Triangles : QRhiGraphicsPipeline::Points);
    pipeline->setTargetBlends({add});
    pipeline->setCullMode(QRhiGraphicsPipeline::None);
    pipeline->setDepthTest(false);
    pipeline->setDepthWrite(false);

    if (!pipeline->create()) {
        delete pipeline;
        m_pointsRefused = true;
        tell(QStringLiteral("particles: the graphics device would not draw them"));
        return false;
    }

    m_pointsPipeline.reset(pipeline);
    m_pointsReadFrom = particles;
    return true;
}

void ShadertoyRenderer::draw(QRhiCommandBuffer* cb, Pass& pass, const QSize& size) {
    cb->setGraphicsPipeline(pass.pipeline.get());
    cb->setViewport(
        QRhiViewport(0, 0, static_cast<float>(size.width()), static_cast<float>(size.height())));
    cb->setShaderResources(pass.bindings.get());
    const QRhiCommandBuffer::VertexInput input(m_covering.get(), 0);
    cb->setVertexInput(0, 1, &input);
    cb->draw(3);
}

void ShadertoyRenderer::render(QRhiCommandBuffer* cb) {
    QRhiRenderTarget* target = renderTarget();
    QRhiResourceUpdateBatch* updates = m_rhi->nextResourceUpdateBatch();

    const bool ready = buildShared();
    if (ready && m_bakedVersion != m_codeVersion) {
        bake();
    }

    const QSize full = target->pixelSize();
    Pass* image = m_passes.empty() ? nullptr : &m_passes.back();
    Pass* buffer = m_passes.size() > 1 ? &m_passes.front() : nullptr;

    // Buffer A is the small one: the scale is its, and the picture reading
    // it is drawn at the item's full size.
    //
    // Unless it keeps particles: then it is a square of them, one a texel,
    // and the scale is the points' picture's instead.
    const bool particles = buffer != nullptr && m_particles > 0;
    const auto scaled = [&](int length) {
        return std::max(1, static_cast<int>(std::lround(length * m_renderScale)));
    };
    QSize small;
    QSize pointsSize;
    if (particles) {
        small = QSize(m_particles, m_particles);
        pointsSize = QSize(scaled(full.width()), scaled(full.height()));
    } else if (buffer != nullptr) {
        small = QSize(scaled(full.width()), scaled(full.height()));
        // Never so small that the corner a shader keeps its numbers in no
        // longer fits: an orb an inch across still has all of them.
        const int least = std::max(1, std::min(small.width(), small.height()));
        if (least < kLeastBuffer) {
            small = QSize(qCeil(small.width() * qreal(kLeastBuffer) / least),
                          qCeil(small.height() * qreal(kLeastBuffer) / least));
        }
    }

    bool drawable = ready && image != nullptr;
    if (drawable && buffer != nullptr) {
        drawable = sizeBuffer(*buffer, small);
    }
    if (drawable && particles) {
        drawable = sizePoints(pointsSize);
    }

    QRhiTexture* cover = ready ? artworkTexture() : nullptr;
    QRhiTexture* wall = ready ? wallpaperTexture() : nullptr;
    Channels forBuffer{m_sound.get(), m_black.get(), wall, cover};
    if (drawable && buffer != nullptr && buffer->previous) {
        forBuffer[1] = buffer->previous.get();
    }
    if (drawable && particles) {
        // The points as they were drawn last frame, for particles that
        // answer to how crowded it is round them; and, by its size, the
        // screen's shape, which a square of particles cannot tell them.
        forBuffer[2] = m_points.get();
    }
    Channels forImage{m_sound.get(), m_black.get(), wall, cover};
    if (drawable && buffer != nullptr) {
        forImage = particles
                       ? Channels{m_points.get(), m_sound.get(), buffer->texture.get(), cover}
                       : Channels{buffer->texture.get(), m_sound.get(), wall, cover};
        drawable = buildPass(*buffer, buffer->descriptor.get(), forBuffer);
    }
    if (drawable && particles) {
        drawable = buildPoints(buffer->texture.get());
    }
    drawable = drawable && buildPass(*image, target->renderPassDescriptor(), forImage);

    if (drawable) {
        if (!m_coveringUploaded) {
            updates->uploadStaticBuffer(m_covering.get(), kCovering);
            m_coveringUploaded = true;
        }

        if (m_artwork && !m_artworkUploaded && !m_artworkImage.isNull()) {
            updates->uploadTexture(m_artwork.get(), m_artworkImage);
            m_artworkUploaded = true;
        }

        if (m_wallpaper && !m_wallpaperUploaded && !m_wallpaperImage.isNull()) {
            updates->uploadTexture(m_wallpaper.get(), m_wallpaperImage);
            updates->generateMips(m_wallpaper.get());
            m_wallpaperUploaded = true;
        }

        if (!m_blackUploaded) {
            QImage black(1, 1, QImage::Format_RGBA8888);
            black.fill(Qt::black);
            updates->uploadTexture(m_black.get(), black);
            m_blackUploaded = true;
        }

        // The sound, as bytes: Shadertoy's texture is eight bits a value.
        const int width = ShadertoyItem::kAudioWidth;
        const int channels = m_soundFormat == QRhiTexture::R8 ? 1 : 4;
        QByteArray bytes(width * 2 * channels, '\0');
        for (int row = 0; row < 2; ++row) {
            for (int index = 0; index < width; ++index) {
                const int at = row * width + index;
                const float silent = row == 0 ? 0.0F : 0.5F;
                const float value = at < m_audio.size() ? m_audio.at(at) : silent;
                const auto byte = static_cast<char>(
                    static_cast<unsigned char>(std::clamp(value, 0.0F, 1.0F) * 255.0F + 0.5F));
                for (int channel = 0; channel < channels; ++channel) {
                    bytes[(at * channels) + channel] = byte;
                }
            }
        }
        QRhiTextureSubresourceUploadDescription sound(bytes);
        sound.setSourceSize(QSize(width, 2));
        updates->uploadTexture(m_sound.get(), QRhiTextureUploadDescription({0, 0, sound}));

        if (buffer != nullptr) {
            writeNumbers(updates, *buffer, small, forBuffer);

            if (particles) {
                std::array<float, 8> numbers{static_cast<float>(m_particles),
                                             static_cast<float>(m_particles),
                                             m_rhi->isYUpInNDC() != m_rhi->isYUpInFramebuffer()
                                                 ? 1.0F
                                                 : 0.0F,
                                             static_cast<float>(m_strand),
                                             static_cast<float>(pointsSize.width()),
                                             static_cast<float>(pointsSize.height()),
                                             0.0F,
                                             0.0F};
                updates->updateDynamicBuffer(
                    m_pointsUniforms.get(), 0, sizeof(numbers), numbers.data());
            }

            // What it drew last frame, for it to read: nothing at all the
            // first time, so that a shader can tell it is starting.
            if (buffer->previous) {
                if (!buffer->previousCleared) {
                    const QRhiTexture::Format format = bufferFormat();
                    const int perTexel = format == QRhiTexture::RGBA32F   ? 16
                                         : format == QRhiTexture::RGBA16F ? 8
                                                                          : 4;
                    const qsizetype size =
                        static_cast<qsizetype>(small.width()) * small.height() * perTexel;
                    QRhiTextureSubresourceUploadDescription nothing(QByteArray(size, '\0'));
                    nothing.setSourceSize(small);
                    updates->uploadTexture(buffer->previous.get(),
                                           QRhiTextureUploadDescription({0, 0, nothing}));
                    buffer->previousCleared = true;
                } else {
                    updates->copyTexture(buffer->previous.get(), buffer->texture.get());
                }
            }
        }
        writeNumbers(updates, *image, full, forImage);
    }

    // Buffer A first, into its own picture; everything uploaded goes in
    // with it, and is there for the pass after.
    if (drawable && buffer != nullptr) {
        cb->beginPass(buffer->target.get(), Qt::black, {1.0F, 0}, updates);
        draw(cb, *buffer, small);
        cb->endPass();
        updates = nullptr;
    }

    // Then every particle, a point each, added up into the points' picture.
    if (drawable && particles) {
        cb->beginPass(m_pointsTarget.get(), Qt::transparent, {1.0F, 0});
        cb->setGraphicsPipeline(m_pointsPipeline.get());
        cb->setViewport(QRhiViewport(0,
                                     0,
                                     static_cast<float>(pointsSize.width()),
                                     static_cast<float>(pointsSize.height())));
        cb->setShaderResources(m_pointsBindings.get());
        const auto across = static_cast<quint32>(m_particles);
        // Only whole lines: what is left over at the end of the buffer is
        // for it to keep numbers of its own in.
        const quint32 every = across * across;
        const auto line = static_cast<quint32>(m_strand);
        cb->draw(line > 0 ? every / line * line * 6U : every * (m_dots ? 6U : 1U));
        cb->endPass();
    }

    cb->beginPass(target, Qt::transparent, {1.0F, 0}, updates);
    if (drawable) {
        draw(cb, *image, full);
    }
    cb->endPass();
}

}  // namespace

ShadertoyItem::ShadertoyItem(QQuickItem* parent) : QQuickRhiItem(parent) {
    // What comes out is premultiplied: opaque as Shadertoy draws it, or
    // with no alpha at all where it is added as light.
    setAlphaBlending(true);
}

ShadertoyItem::~ShadertoyItem() = default;

QString ShadertoyItem::shader() const {
    return m_shader;
}

void ShadertoyItem::setShader(const QString& shader) {
    if (m_shader == shader) {
        return;
    }

    m_shader = shader;
    load();
    emit shaderChanged();
    update();
}

QString ShadertoyItem::bufferA() const {
    return m_bufferA;
}

void ShadertoyItem::setBufferA(const QString& bufferA) {
    if (m_bufferA == bufferA) {
        return;
    }

    m_bufferA = bufferA;
    load();
    fitBuffer();
    emit shaderChanged();
    update();
}

namespace {

// A shader's text, or why there is none.
[[nodiscard]] QByteArray shaderText(const QString& setting, QString* problem) {
    const QString path = shadertoy::pathOf(setting);
    if (path.isEmpty()) {
        *problem = QStringLiteral("no shader is chosen");
        return {};
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *problem = QStringLiteral("could not read %1").arg(path);
        return {};
    }

    const QByteArray code = file.readAll();
    if (code.trimmed().isEmpty()) {
        *problem = QStringLiteral("%1 is empty").arg(path);
        return {};
    }
    return shadertoy::withParts(code, QFileInfo(path).path());
}

}  // namespace

void ShadertoyItem::load() {
    QString problem;
    QByteArray code = shaderText(m_shader, &problem);

    QByteArray bufferCode;
    if (problem.isEmpty() && !m_bufferA.trimmed().isEmpty()) {
        QString bufferProblem;
        bufferCode = shaderText(m_bufferA, &bufferProblem);
        if (!bufferProblem.isEmpty()) {
            problem = QStringLiteral("Buffer A: %1").arg(bufferProblem);
        }
    }

    // Both or neither: a picture that reads a Buffer A that is not there
    // would read black and look broken rather than be said to be.
    m_code = problem.isEmpty() ? code : QByteArray{};
    m_bufferCode = problem.isEmpty() ? bufferCode : QByteArray{};
    ++m_codeVersion;

    if (!problem.isEmpty()) {
        qCWarning(logShadertoy).noquote() << problem;
    }
    m_loadError = problem;
    setError(problem);
}

qreal ShadertoyItem::time() const {
    return m_time;
}

void ShadertoyItem::setTime(qreal time) {
    if (qFuzzyCompare(m_time, time)) {
        return;
    }
    m_time = time;
    emit movedChanged();
    update();
}

qreal ShadertoyItem::timeDelta() const {
    return m_timeDelta;
}

void ShadertoyItem::setTimeDelta(qreal delta) {
    if (qFuzzyCompare(m_timeDelta, delta)) {
        return;
    }
    m_timeDelta = delta;
    emit movedChanged();
}

int ShadertoyItem::frameCount() const {
    return m_frameCount;
}

void ShadertoyItem::setFrameCount(int count) {
    if (m_frameCount == count) {
        return;
    }
    m_frameCount = count;
    emit movedChanged();
    update();
}

QList<float> ShadertoyItem::audio() const {
    return m_audio;
}

void ShadertoyItem::setAudio(const QList<float>& audio) {
    // Handed again with every step of the scene, the same as before
    // between the clock's pictures: only a change is worth drawing.
    if (m_audio == audio) {
        return;
    }
    m_audio = audio;
    emit movedChanged();
    update();
}

bool ShadertoyItem::additive() const {
    return m_additive;
}

void ShadertoyItem::setAdditive(bool additive) {
    if (m_additive == additive) {
        return;
    }
    m_additive = additive;
    emit movedChanged();
    update();
}

bool ShadertoyItem::seeThrough() const {
    return m_seeThrough;
}

void ShadertoyItem::setSeeThrough(bool seeThrough) {
    if (m_seeThrough == seeThrough) {
        return;
    }
    m_seeThrough = seeThrough;
    emit movedChanged();
    update();
}

QColor ShadertoyItem::tint() const {
    return m_tint;
}

void ShadertoyItem::setTint(const QColor& tint) {
    if (m_tint == tint) {
        return;
    }
    m_tint = tint;
    emit movedChanged();
    update();
}

qreal ShadertoyItem::glow() const {
    return m_glow;
}

void ShadertoyItem::setGlow(qreal glow) {
    if (qFuzzyCompare(m_glow, glow)) {
        return;
    }
    m_glow = glow;
    emit movedChanged();
    update();
}

bool ShadertoyItem::showCover() const {
    return m_showCover;
}

void ShadertoyItem::setShowCover(bool show) {
    if (m_showCover == show) {
        return;
    }
    m_showCover = show;
    emit movedChanged();
    update();
}

QVector3D ShadertoyItem::place() const {
    return m_place;
}

void ShadertoyItem::setPlace(const QVector3D& place) {
    if (m_place == place) {
        return;
    }
    m_place = place;
    emit movedChanged();
    update();
}

QVector3D ShadertoyItem::surroundings() const {
    return m_surroundings;
}

void ShadertoyItem::setSurroundings(const QVector3D& surroundings) {
    if (m_surroundings == surroundings) {
        return;
    }

    // Not a reason to draw: the clock's next picture takes it along. Every
    // picture drawn steps Buffer A by a frame, so one drawn for this between
    // two of the clock's would hurry whatever Buffer A remembers.
    m_surroundings = surroundings;
    emit surroundingsChanged();
}

QUrl ShadertoyItem::artwork() const {
    return m_artwork;
}

void ShadertoyItem::setArtwork(const QUrl& artwork) {
    if (m_artwork == artwork) {
        return;
    }
    m_artwork = artwork;

    // Read here, once, rather than by the renderer every time it asks. A
    // thousand pixels square is as much as a cover is ever fetched at, and
    // more than a shader needs: it is made smaller still.
    QImage image;
    if (artwork.isLocalFile()) {
        image.load(artwork.toLocalFile());
    }
    if (!image.isNull()) {
        if (image.width() > 512 || image.height() > 512) {
            image = image.scaled(512, 512, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        // Turned over: Shadertoy has a picture's bottom row at v = 0.
        image = image.convertToFormat(QImage::Format_RGBA8888).mirrored(false, true);
    }
    m_artworkImage = image;
    ++m_artworkVersion;

    emit artworkChanged();
    update();
}

QImage ShadertoyItem::artworkImage() const {
    return m_artworkImage;
}

int ShadertoyItem::artworkVersion() const {
    return m_artworkVersion;
}

bool ShadertoyItem::dots() const {
    return m_dots;
}

void ShadertoyItem::setDots(bool dots) {
    if (m_dots == dots) {
        return;
    }
    m_dots = dots;
    ++m_codeVersion;
    emit shaderChanged();
    update();
}

int ShadertoyItem::strand() const {
    return m_strand;
}

void ShadertoyItem::setStrand(int strand) {
    const int clamped = std::max(0, strand);
    if (m_strand == clamped) {
        return;
    }
    m_strand = clamped;
    ++m_codeVersion;
    emit shaderChanged();
    update();
}

bool ShadertoyItem::readsWallpaper() const {
    return m_readsWallpaper;
}

void ShadertoyItem::setReadsWallpaper(bool reads) {
    if (m_readsWallpaper == reads) {
        return;
    }
    m_readsWallpaper = reads;
    loadWallpaper();
    emit wallpaperChanged();
}

QUrl ShadertoyItem::wallpaper() const {
    return m_wallpaper;
}

void ShadertoyItem::setWallpaper(const QUrl& wallpaper) {
    if (m_wallpaper == wallpaper) {
        return;
    }
    m_wallpaper = wallpaper;
    loadWallpaper();
    emit wallpaperChanged();
}

QColor ShadertoyItem::wallpaperGround() const {
    return m_wallpaperGround;
}

void ShadertoyItem::setWallpaperGround(const QColor& ground) {
    if (m_wallpaperGround == ground) {
        return;
    }
    m_wallpaperGround = ground;
    loadWallpaper();
    emit wallpaperChanged();
}

QSize ShadertoyItem::screenSize() const {
    return m_screenSize;
}

void ShadertoyItem::setScreenSize(const QSize& size) {
    if (m_screenSize == size) {
        return;
    }
    m_screenSize = size;
    loadWallpaper();
    emit wallpaperChanged();
}

QImage ShadertoyItem::wallpaperImage() const {
    return m_wallpaperImage;
}

int ShadertoyItem::wallpaperVersion() const {
    return m_wallpaperVersion;
}

namespace {

// The wallpaper as it lies on a screen of that shape: scaled until it covers
// it and cut evenly at both sides, as the wallpaper itself is drawn. No more
// of it than a full HD screen has, which is as much as is seen of it through
// anything drawn here. Turned over, since a shader has a picture's bottom row
// at v = 0.
[[nodiscard]] QImage wallpaperAsItLies(const QString& path, const QColor& ground, const QSize& screen) {
    const qreal shrink = std::min(1.0, 1920.0 / std::max(1, screen.width()));
    const QSize size(std::max(2, qRound(screen.width() * shrink)),
                     std::max(2, qRound(screen.height() * shrink)));

    QImage picture;
    if (!path.isEmpty()) {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        // Turned a quarter by what its camera wrote, its sides change places
        // after it is read.
        const bool onItsSide = reader.transformation() & QImageIOHandler::TransformationRotate90;
        const QSize as = onItsSide ? size.transposed() : size;
        const QSize whole = reader.size();
        if (whole.isValid()) {
            reader.setScaledSize(whole.scaled(as, Qt::KeepAspectRatioByExpanding));
        }
        picture = reader.read();
    }

    // One colour needs no more than a few pixels of it, in the screen's shape
    // still, which is how a shader knows it.
    if (picture.isNull()) {
        QImage plain(size.scaled(64, 64, Qt::KeepAspectRatio).expandedTo(QSize(2, 2)),
                     QImage::Format_RGBA8888);
        plain.fill(ground.alpha() > 0 ? QColor(ground.rgb()) : QColor(18, 20, 28));
        return plain;
    }

    QImage laid(size, QImage::Format_RGBA8888_Premultiplied);
    laid.fill(ground.alpha() > 0 ? QColor(ground.rgb()) : QColor(Qt::black));
    QPainter painter(&laid);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    const QSizeF covering = QSizeF(picture.size()).scaled(QSizeF(size), Qt::KeepAspectRatioByExpanding);
    painter.drawImage(QRectF(QPointF((size.width() - covering.width()) / 2.0,
                                     (size.height() - covering.height()) / 2.0),
                             covering),
                      picture);
    painter.end();
    return laid.mirrored(false, true);
}

}  // namespace

void ShadertoyItem::loadWallpaper() {
    // Whatever is still being read is for what it was before.
    const int asked = ++m_wallpaperAsked;

    if (!m_readsWallpaper || m_screenSize.isEmpty()) {
        if (!m_wallpaperImage.isNull()) {
            m_wallpaperImage = QImage();
            ++m_wallpaperVersion;
            update();
        }
        return;
    }

    // A photograph takes long enough to read that a frame would be missed for
    // it. The last one stays until the new one is there.
    const QPointer<ShadertoyItem> item(this);
    const QString path = m_wallpaper.isLocalFile() ? m_wallpaper.toLocalFile() : QString{};
    const QColor ground = m_wallpaperGround;
    const QSize screen = m_screenSize;
    QThreadPool::globalInstance()->start([item, asked, path, ground, screen] {
        const QImage laid = wallpaperAsItLies(path, ground, screen);
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [item, asked, laid] {
                if (item.isNull() || item->m_wallpaperAsked != asked) {
                    return;
                }
                item->m_wallpaperImage = laid;
                ++item->m_wallpaperVersion;
                item->update();
            },
            Qt::QueuedConnection);
    });
}

int ShadertoyItem::particles() const {
    return m_particles;
}

void ShadertoyItem::setParticles(int particles) {
    const int clamped = std::clamp(particles, 0, kMostParticles);
    if (m_particles == clamped) {
        return;
    }
    m_particles = clamped;
    // Buffer A is another shape altogether, so it is made again.
    ++m_codeVersion;
    emit shaderChanged();
    update();
}

qreal ShadertoyItem::renderScale() const {
    return m_renderScale;
}

void ShadertoyItem::setRenderScale(qreal scale) {
    const qreal clamped = std::clamp<qreal>(scale, 0.1, 1.0);
    if (qFuzzyCompare(m_renderScale, clamped)) {
        return;
    }
    m_renderScale = clamped;
    fitBuffer();
    emit renderScaleChanged();
    update();
}

void ShadertoyItem::geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry) {
    QQuickRhiItem::geometryChange(newGeometry, oldGeometry);
    fitBuffer();
}

void ShadertoyItem::itemChange(ItemChange change, const ItemChangeData& value) {
    QQuickRhiItem::itemChange(change, value);
    if (change == ItemDevicePixelRatioHasChanged || change == ItemSceneChange) {
        fitBuffer();
    }
}

void ShadertoyItem::fitBuffer() {
    // At full size the item sizes the picture itself, as it always did.
    // With a Buffer A it is Buffer A that is made small, by the renderer;
    // the picture reading it stays sharp.
    if (m_renderScale >= 0.999 || !m_bufferA.trimmed().isEmpty()) {
        setFixedColorBufferWidth(0);
        setFixedColorBufferHeight(0);
        return;
    }

    const qreal ratio = window() != nullptr ? window()->effectiveDevicePixelRatio() : 1.0;
    const auto pixels = [&](qreal length) {
        return std::max(1, static_cast<int>(std::lround(length * ratio * m_renderScale)));
    };
    setFixedColorBufferWidth(pixels(width()));
    setFixedColorBufferHeight(pixels(height()));
}

QString ShadertoyItem::error() const {
    return m_error;
}

void ShadertoyItem::setError(const QString& error) {
    // The renderer clearing the error once the shader built must not hide
    // a file that could not be read: that is said here, and stands.
    const QString shown = error.isEmpty() ? m_loadError : error;
    if (m_error == shown) {
        return;
    }
    m_error = shown;
    emit errorChanged();
}

QByteArray ShadertoyItem::code() const {
    return m_code;
}

QByteArray ShadertoyItem::bufferCode() const {
    return m_bufferCode;
}

int ShadertoyItem::codeVersion() const {
    return m_codeVersion;
}

QQuickRhiItemRenderer* ShadertoyItem::createRenderer() {
    return new ShadertoyRenderer;
}

}  // namespace lw::view
