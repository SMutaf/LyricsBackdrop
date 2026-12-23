#pragma once

#include <QByteArray>
#include <QColor>
#include <QVector3D>
#include <QImage>
#include <QSize>
#include <QUrl>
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
    // iChannel0: Shadertoy's Buffer A. Empty for none. A Buffer A that
    // reads iChannel1 reads what it drew itself the frame before -- black
    // the first time -- which is how a buffer keeps state from frame to
    // frame.
    Q_PROPERTY(QString bufferA READ bufferA WRITE setBufferA NOTIFY shaderChanged)

    // Particles kept in Buffer A rather than a picture: this many across it
    // and as many down, one a texel, each where it is in .xy as a share of
    // the screen and how it is moving in .zw. Every one is drawn as a point
    // of light, added up into a picture the shader reads as iChannel0 --
    // .r how many landed on a pixel, .g how fast they were going -- with
    // the sound in iChannel1 and the particles themselves in iChannel2.
    // Buffer A reads the points of the frame before as iChannel2, whose
    // size is the screen's. Nought for none.
    Q_PROPERTY(int particles READ particles WRITE setParticles NOTIFY shaderChanged)

    // The particles drawn as round dots of a size of their own rather than
    // as single pixels. Buffer A then says of each: where it is in .xy, as
    // before; in .z its radius in sixteenths of a pixel, a whole number,
    // and in the part after the point how strong it is; and in .w whatever
    // the picture is to colour it by. One with no radius is not drawn, so a
    // buffer can keep numbers of its own in those. The points' picture has
    // in .r how much dot is on a pixel and in .g that much of the .w, and in
    // .a and .b the same of a soft light round each.
    Q_PROPERTY(bool dots READ dots WRITE setDots NOTIFY shaderChanged)

    // The particles joined up into lines rather than drawn one by one: this
    // many of them, one after another, make one line that runs back into its
    // start, and so on through the buffer. Each is as a dot is, its radius
    // half the line's width there; their picture has in .r and .g what the
    // dots' has, the most of any line on a pixel rather than their sum, in .b
    // the most of the light round them, and in .a that light added up. Nought
    // for none.
    Q_PROPERTY(int strand READ strand WRITE setStrand NOTIFY shaderChanged)

    // The wallpaper the shader is drawn over, for one that is seen through
    // or that mirrors what is round it: every pass that has no particles
    // reads it as iChannel2, (0, 0) the screen's bottom left and (1, 1) its
    // top right, with smaller pictures of it to read where it is to be
    // blurred. The colour is what is behind it, or the whole of it where the
    // desktop has no picture; the size is the screen's, whose shape the
    // picture is cut to. Read off the thread that draws the window, so for a
    // moment there is none, and iChannel2 is one black pixel.
    Q_PROPERTY(bool readsWallpaper READ readsWallpaper WRITE setReadsWallpaper NOTIFY wallpaperChanged)
    Q_PROPERTY(QUrl wallpaper READ wallpaper WRITE setWallpaper NOTIFY wallpaperChanged)
    Q_PROPERTY(QColor wallpaperGround READ wallpaperGround WRITE setWallpaperGround NOTIFY wallpaperChanged)
    Q_PROPERTY(QSize screenSize READ screenSize WRITE setScreenSize NOTIFY wallpaperChanged)

    // The cover of the song that is playing, which every pass reads as
    // iChannel3, the right way up as Shadertoy has a picture: (0, 0) its
    // bottom left. Black where there is none.
    Q_PROPERTY(QUrl artwork READ artwork WRITE setArtwork NOTIFY artworkChanged)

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

    // The layer's colour, its glow and whether the cover is shown, handed
    // to the shader as lw_tint and lw_options for one that answers them.
    Q_PROPERTY(QColor tint READ tint WRITE setTint NOTIFY movedChanged)
    Q_PROPERTY(qreal glow READ glow WRITE setGlow NOTIFY movedChanged)
    Q_PROPERTY(bool showCover READ showCover WRITE setShowCover NOTIFY movedChanged)

    // Where a shader that places itself is to draw itself: across and down
    // the screen, and its size as a share of the screen's height. Nought
    // size for one that does not.
    Q_PROPERTY(QVector3D place READ place WRITE setPlace NOTIFY movedChanged)

    // What is round it, handed over as lw_scene: how far through the song
    // it is, how far down the screen a taskbar starts, and how light the
    // wallpaper is, each from nought to one.
    Q_PROPERTY(QVector3D surroundings READ surroundings WRITE setSurroundings NOTIFY surroundingsChanged)

    // How much of its own size, in pixels, it is drawn at: one is every
    // pixel it covers, a half is a quarter of them. The picture is
    // stretched back over the whole item, smoothly. With a Buffer A, it is
    // Buffer A that is drawn small, and the shader reading it at full size.
    Q_PROPERTY(qreal renderScale READ renderScale WRITE setRenderScale NOTIFY renderScaleChanged)

    // Why nothing is drawn, when nothing is; empty when the shader built.
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    static constexpr int kAudioWidth = 512;
    static constexpr int kMostParticles = 2048;

    explicit ShadertoyItem(QQuickItem* parent = nullptr);
    ~ShadertoyItem() override;

    [[nodiscard]] QString shader() const;
    void setShader(const QString& shader);

    [[nodiscard]] QString bufferA() const;
    void setBufferA(const QString& bufferA);

    [[nodiscard]] QUrl artwork() const;
    void setArtwork(const QUrl& artwork);

    // What the renderer reads: the cover as a picture, and a number that
    // changes whenever it does.
    [[nodiscard]] QImage artworkImage() const;
    [[nodiscard]] int artworkVersion() const;

    [[nodiscard]] int particles() const;
    void setParticles(int particles);

    [[nodiscard]] bool dots() const;
    void setDots(bool dots);

    [[nodiscard]] int strand() const;
    void setStrand(int strand);

    [[nodiscard]] bool readsWallpaper() const;
    void setReadsWallpaper(bool reads);

    [[nodiscard]] QUrl wallpaper() const;
    void setWallpaper(const QUrl& wallpaper);

    [[nodiscard]] QColor wallpaperGround() const;
    void setWallpaperGround(const QColor& ground);

    [[nodiscard]] QSize screenSize() const;
    void setScreenSize(const QSize& size);

    // As the cover: the picture the renderer reads, and a number that
    // changes whenever it does.
    [[nodiscard]] QImage wallpaperImage() const;
    [[nodiscard]] int wallpaperVersion() const;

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

    [[nodiscard]] QColor tint() const;
    void setTint(const QColor& tint);

    [[nodiscard]] qreal glow() const;
    void setGlow(qreal glow);

    [[nodiscard]] bool showCover() const;
    void setShowCover(bool show);

    [[nodiscard]] QVector3D place() const;
    void setPlace(const QVector3D& place);

    [[nodiscard]] QVector3D surroundings() const;
    void setSurroundings(const QVector3D& surroundings);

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
    void surroundingsChanged();
    void errorChanged();
    void renderScaleChanged();
    void artworkChanged();
    void wallpaperChanged();

protected:
    QQuickRhiItemRenderer* createRenderer() override;
    void geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData& value) override;

private:
    void load();

    // Has the wallpaper read again, for whatever it now is.
    void loadWallpaper();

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
    QColor m_tint = Qt::white;
    qreal m_glow = 0.35;
    bool m_showCover = true;
    QVector3D m_place;
    QVector3D m_surroundings{0.0F, 1.0F, 0.0F};
    qreal m_renderScale = 1.0;
    int m_particles = 0;
    bool m_dots = false;
    int m_strand = 0;
    QUrl m_artwork;
    QImage m_artworkImage;
    int m_artworkVersion = 0;
    bool m_readsWallpaper = false;
    QUrl m_wallpaper;
    QColor m_wallpaperGround = Qt::transparent;
    QSize m_screenSize;
    QImage m_wallpaperImage;
    int m_wallpaperVersion = 0;
    int m_wallpaperAsked = 0;

    QString m_error;
};

}  // namespace lw::view
