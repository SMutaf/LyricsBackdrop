#pragma once

#include <QByteArray>
#include <QList>
#include <QQuickRhiItem>
#include <QString>
#include <QtGlobal>

namespace lw::view {

// A shader written for Shadertoy, over the whole item.
//
// It is handed the setting that names the shader (see shadertoy::pathOf),
// reads the file, and draws it each frame with what Shadertoy would give
// it: iTime, iTimeDelta, iFrame, iResolution, and the sound in iChannel0 as
// a texture of 512 by 2, a row of spectrum over a row of waveform. The
// clock and the sound arrive from the style model rather than being kept
// here, so the shader runs on the song's time, and stops with it.
//
// A shader that does not build is not an error anywhere but here: the
// item draws nothing, and says why in `error` and in the log, with the
// line in the shader's own file.
//
// One pass for now. Shadertoy's Buffer A to D are passes drawn into
// textures that later passes read as channels; the renderer keeps its
// passes as a list for that reason, and channels one to three are already
// declared, black, waiting for them.
class ShadertoyItem : public QQuickRhiItem {
    Q_OBJECT

    // Which shader, as the layer's setting has it.
    Q_PROPERTY(QString shader READ shader WRITE setShader NOTIFY shaderChanged)

    // A pass drawn before it into a picture of its own, which it reads as
    // iChannel0: Shadertoy's Buffer A. Empty for none.
    Q_PROPERTY(QString bufferA READ bufferA WRITE setBufferA NOTIFY shaderChanged)

    // The shader's clock, and how many frames it has drawn.
    Q_PROPERTY(qreal time READ time WRITE setTime NOTIFY movedChanged)
    Q_PROPERTY(qreal timeDelta READ timeDelta WRITE setTimeDelta NOTIFY movedChanged)
    Q_PROPERTY(int frameCount READ frameCount WRITE setFrameCount NOTIFY movedChanged)

    // The sound: 512 values of spectrum, then 512 of waveform, each from
    // nothing to one; then, if there, four for the drums (kick, snare,
    // hi-hat, beat), which the shader reads as lw_drums.
    Q_PROPERTY(QList<float> audio READ audio WRITE setAudio NOTIFY movedChanged)

    // Added to the scene as light rather than laid over it.
    Q_PROPERTY(bool additive READ additive WRITE setAdditive NOTIFY movedChanged)

    // The shader's own alpha used as how much of each pixel it covers, so
    // what it leaves out shows what is underneath: a shape on the
    // wallpaper rather than a shape on a painted background.
    Q_PROPERTY(bool seeThrough READ seeThrough WRITE setSeeThrough NOTIFY movedChanged)

    // How much of its own size, in pixels, it is drawn at: one is every
    // pixel it covers, a half is a quarter of them. The picture is
    // stretched back over the whole item, smoothly. With a Buffer A, it is
    // Buffer A that is drawn small, and the shader reading it at full size.
    Q_PROPERTY(qreal renderScale READ renderScale WRITE setRenderScale NOTIFY renderScaleChanged)

    // Why nothing is drawn, when nothing is; empty when the shader built.
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    static constexpr int kAudioWidth = 512;

    explicit ShadertoyItem(QQuickItem* parent = nullptr);
    ~ShadertoyItem() override;

    [[nodiscard]] QString shader() const;
    void setShader(const QString& shader);

    [[nodiscard]] QString bufferA() const;
    void setBufferA(const QString& bufferA);

    [[nodiscard]] qreal time() const;
    void setTime(qreal time);

    [[nodiscard]] qreal timeDelta() const;
    void setTimeDelta(qreal delta);

    [[nodiscard]] int frameCount() const;
    void setFrameCount(int count);

    [[nodiscard]] QList<float> audio() const;
    void setAudio(const QList<float>& audio);

    [[nodiscard]] bool additive() const;
    void setAdditive(bool additive);

    [[nodiscard]] bool seeThrough() const;
    void setSeeThrough(bool seeThrough);

    [[nodiscard]] qreal renderScale() const;
    void setRenderScale(qreal scale);

    [[nodiscard]] QString error() const;

    // What the renderer reads: the shader's text, and a number that
    // changes whenever it does.
    [[nodiscard]] QByteArray code() const;
    [[nodiscard]] QByteArray bufferCode() const;
    [[nodiscard]] int codeVersion() const;

    // Said by the renderer, from the thread it draws on.
    Q_INVOKABLE void setError(const QString& error);

signals:
    void shaderChanged();
    void movedChanged();
    void errorChanged();
    void renderScaleChanged();

protected:
    QQuickRhiItemRenderer* createRenderer() override;
    void geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData& value) override;

private:
    void load();

    // Sizes the picture it draws into from its own size and the scale.
    void fitBuffer();

    QString m_shader;
    QString m_bufferA;
    QByteArray m_code;
    QByteArray m_bufferCode;
    int m_codeVersion = 0;
    QString m_loadError;

    qreal m_time = 0.0;
    qreal m_timeDelta = 0.0;
    int m_frameCount = 0;
    QList<float> m_audio;
    bool m_additive = false;
    bool m_seeThrough = false;
    qreal m_renderScale = 1.0;

    QString m_error;
};

}  // namespace lw::view
