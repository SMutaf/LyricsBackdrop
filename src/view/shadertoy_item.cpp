#include "view/shadertoy_item.h"

#include "view/shadertoy_source.h"

#include <QDateTime>
#include <QFile>
#include <QLoggingCategory>
#include <QMetaObject>
#include <QPointer>
#include <QQuickWindow>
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

    QRhi* m_rhi = nullptr;
    QPointer<ShadertoyItem> m_item;

    QShader m_vertex;
    std::unique_ptr<QRhiBuffer> m_covering;
    std::unique_ptr<QRhiTexture> m_sound;
    std::unique_ptr<QRhiTexture> m_black;
    std::unique_ptr<QRhiSampler> m_sampler;
    QRhiTexture::Format m_soundFormat = QRhiTexture::RGBA8;
    QRhiTexture::Format m_bufferFormat = QRhiTexture::RGBA8;
    bool m_sharedBuilt = false;
    bool m_sharedFailed = false;
    bool m_coveringUploaded = false;
    bool m_blackUploaded = false;

    std::vector<Pass> m_passes;

    QByteArray m_code;
    QByteArray m_bufferCode;
    int m_codeVersion = -1;
    int m_bakedVersion = -1;

    float m_time = 0.0F;
    float m_timeDelta = 0.0F;
    int m_frame = 0;
    bool m_additive = false;
    bool m_seeThrough = false;
    qreal m_renderScale = 1.0;
    QList<float> m_audio;
};

void ShadertoyRenderer::initialize(QRhiCommandBuffer* cb) {
    Q_UNUSED(cb)

    if (m_rhi != rhi()) {
        forgetEverything();
        m_rhi = rhi();
    }
}

void ShadertoyRenderer::forgetEverything() {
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
    }

    m_time = static_cast<float>(toy->time());
    m_timeDelta = static_cast<float>(toy->timeDelta());
    m_frame = toy->frameCount();
    m_additive = toy->additive();
    m_seeThrough = toy->seeThrough();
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

    // Read smoothly and never wrapped, as Shadertoy reads its sound and,
    // by default, its buffers.
    m_sampler.reset(m_rhi->newSampler(QRhiSampler::Linear,
                                      QRhiSampler::Linear,
                                      QRhiSampler::None,
                                      QRhiSampler::ClampToEdge,
                                      QRhiSampler::ClampToEdge));

    if (!m_vertex.isValid() || !m_covering->create() || !m_sound->create() ||
        !m_black->create() || !m_sampler->create()) {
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
    pass.target.reset();
    pass.descriptor.reset();

    pass.texture.reset(m_rhi->newTexture(m_bufferFormat, size, 1, QRhiTexture::RenderTarget));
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
        QRhiShaderResourceBinding::sampledTexture(3, fragment, channels[2], m_sampler.get()),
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

    updates->updateDynamicBuffer(pass.uniforms.get(), 0, shadertoy::kUniformBytes, data);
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
    QSize small;
    if (buffer != nullptr) {
        const auto scaled = [&](int length) {
            return std::max(1, static_cast<int>(std::lround(length * m_renderScale)));
        };
        small = QSize(scaled(full.width()), scaled(full.height()));
    }

    bool drawable = ready && image != nullptr;
    if (drawable && buffer != nullptr) {
        drawable = sizeBuffer(*buffer, small);
    }

    Channels forBuffer{m_sound.get(), m_black.get(), m_black.get(), m_black.get()};
    Channels forImage{m_sound.get(), m_black.get(), m_black.get(), m_black.get()};
    if (drawable && buffer != nullptr) {
        forImage = {buffer->texture.get(), m_sound.get(), m_black.get(), m_black.get()};
        drawable = buildPass(*buffer, buffer->descriptor.get(), forBuffer);
    }
    drawable = drawable && buildPass(*image, target->renderPassDescriptor(), forImage);

    if (drawable) {
        if (!m_coveringUploaded) {
            updates->uploadStaticBuffer(m_covering.get(), kCovering);
            m_coveringUploaded = true;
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
    return code;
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
