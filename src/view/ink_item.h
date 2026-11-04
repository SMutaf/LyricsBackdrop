#pragma once

#include <QColor>
#include <QPointF>
#include <QQuickRhiItem>
#include <QString>
#include <QtGlobal>

namespace lw::view {

// Ink, flowing.
//
// Thousands of filaments carried about by a field that curls, leaving
// strands behind them on a sheet that is never wiped clean — only washed a
// little each frame. Nothing is laid out and nothing returns to a resting
// place: a filament carries on from wherever the last frame left it until
// its life runs out, when it is born again near the core.
//
// All of that happens on the graphics card and stays there. Where every
// filament is lives in a pair of float textures that take turns being read
// and written, which is the only way to keep something moving from frame to
// frame without the processor touching it. That needs a graphics device
// that can draw into a float texture; where there is none, whoever puts
// this on screen draws the still sheet instead and this draws nothing.
class InkItem : public QQuickRhiItem {
    Q_OBJECT

    // How many filaments.
    Q_PROPERTY(int count READ count WRITE setCount NOTIFY shapeChanged)

    // How much of the sheet is washed away each frame, which is the one
    // number that decides how long a strand is.
    Q_PROPERTY(qreal fade READ fade WRITE setFade NOTIFY lookChanged)

    // How wide a stroke is and how much ink it lays down.
    Q_PROPERTY(qreal markSize READ markSize WRITE setMarkSize NOTIFY lookChanged)
    Q_PROPERTY(qreal strength READ strength WRITE setStrength NOTIFY lookChanged)

    // How many filaments are alive at all, how much of a burst travels
    // together, how big the curling is, and how long one lives.
    Q_PROPERTY(qreal emission READ emission WRITE setEmission NOTIFY lookChanged)
    Q_PROPERTY(qreal coherence READ coherence WRITE setCoherence NOTIFY lookChanged)
    Q_PROPERTY(qreal noiseScale READ noiseScale WRITE setNoiseScale NOTIFY lookChanged)
    Q_PROPERTY(qreal life READ life WRITE setLife NOTIFY lookChanged)

    // How far the ink has been gathered back into the core, and how far
    // round the gathered cluster's breath has gone.
    Q_PROPERTY(qreal settle READ settle WRITE setSettle NOTIFY movedChanged)
    Q_PROPERTY(qreal clusterBreath READ clusterBreath WRITE setClusterBreath NOTIFY movedChanged)

    // Whether the strands are added to what is behind them or laid over it.
    Q_PROPERTY(bool added READ added WRITE setAdded NOTIFY lookChanged)

    // What the music is doing, which arrives already worked out.
    Q_PROPERTY(qreal burst READ burst WRITE setBurst NOTIFY movedChanged)
    Q_PROPERTY(qreal flow READ flow WRITE setFlow NOTIFY movedChanged)
    Q_PROPERTY(qreal turbulence READ turbulence WRITE setTurbulence NOTIFY movedChanged)
    Q_PROPERTY(qreal detail READ detail WRITE setDetail NOTIFY movedChanged)
    Q_PROPERTY(qreal travelled READ travelled WRITE setTravelled NOTIFY movedChanged)
    Q_PROPERTY(QPointF core READ core WRITE setCore NOTIFY movedChanged)

    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY lookChanged)
    Q_PROPERTY(bool gradient READ gradient WRITE setGradient NOTIFY lookChanged)

    // How much the faint strands are softened, and how far the wet edge is
    // pulled apart. Either can be nothing.
    Q_PROPERTY(qreal depth READ depth WRITE setDepth NOTIFY lookChanged)
    Q_PROPERTY(qreal fringe READ fringe WRITE setFringe NOTIFY lookChanged)

    // How long a step is, in milliseconds. Nothing means the clock: the
    // ink is a thing with a memory, so what moves it is how long the last
    // frame really took.
    //
    // A number instead pins it, which is what lets the same ten seconds of
    // ink be rendered twice and come out the same — and what lets it be
    // rendered faster than it would be watched.
    Q_PROPERTY(qreal stepMs READ stepMs WRITE setStepMs NOTIFY lookChanged)

    // Somewhere to write the state out to, once, as a picture: red and
    // green are where each filament is, blue and alpha how fast it is
    // going. For looking at what the simulation thinks is happening when
    // what it draws says something has gone wrong.
    Q_PROPERTY(QString dumpStateTo READ dumpStateTo WRITE setDumpStateTo NOTIFY lookChanged)

    // Whether this machine can run the simulation at all.
    Q_PROPERTY(bool drawable READ drawable NOTIFY drawableChanged)

public:
    // The most filaments ever asked for, which bounds how big the state
    // can get. A square of texels holds them, so it is a square number.
    static constexpr int kMostParticles = 65536;

    explicit InkItem(QQuickItem* parent = nullptr);
    ~InkItem() override;

    [[nodiscard]] int count() const;
    void setCount(int count);

    [[nodiscard]] qreal fade() const;
    void setFade(qreal fade);

    [[nodiscard]] qreal markSize() const;
    void setMarkSize(qreal markSize);

    [[nodiscard]] qreal strength() const;
    void setStrength(qreal strength);

    [[nodiscard]] qreal emission() const;
    void setEmission(qreal emission);

    [[nodiscard]] qreal coherence() const;
    void setCoherence(qreal coherence);

    [[nodiscard]] qreal noiseScale() const;
    void setNoiseScale(qreal noiseScale);

    [[nodiscard]] qreal life() const;
    void setLife(qreal life);

    [[nodiscard]] qreal settle() const;
    void setSettle(qreal settle);

    [[nodiscard]] qreal clusterBreath() const;
    void setClusterBreath(qreal breath);

    [[nodiscard]] bool added() const;
    void setAdded(bool added);

    [[nodiscard]] qreal burst() const;
    void setBurst(qreal burst);

    [[nodiscard]] qreal flow() const;
    void setFlow(qreal flow);

    [[nodiscard]] qreal turbulence() const;
    void setTurbulence(qreal turbulence);

    [[nodiscard]] qreal detail() const;
    void setDetail(qreal detail);

    [[nodiscard]] qreal travelled() const;
    void setTravelled(qreal travelled);

    [[nodiscard]] QPointF core() const;
    void setCore(const QPointF& core);

    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);

    [[nodiscard]] QColor colorTo() const;
    void setColorTo(const QColor& color);

    [[nodiscard]] bool gradient() const;
    void setGradient(bool gradient);

    [[nodiscard]] qreal depth() const;
    void setDepth(qreal depth);

    [[nodiscard]] qreal fringe() const;
    void setFringe(qreal fringe);

    [[nodiscard]] qreal stepMs() const;
    void setStepMs(qreal stepMs);

    [[nodiscard]] QString dumpStateTo() const;
    void setDumpStateTo(const QString& path);

    [[nodiscard]] bool drawable() const;

    // Said by the renderer, which is the only thing that knows what the
    // graphics device can do. It is called from the render thread.
    void setDrawable(bool drawable);

signals:
    void shapeChanged();
    void lookChanged();
    void movedChanged();
    void drawableChanged();

protected:
    QQuickRhiItemRenderer* createRenderer() override;

private:
    int m_count = 24576;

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
    qreal m_stepMs = 0.0;
    QString m_dumpStateTo;

    qreal m_burst = 0.0;
    qreal m_flow = 0.0;
    qreal m_turbulence = 0.0;
    qreal m_detail = 0.0;
    qreal m_travelled = 0.0;
    QPointF m_core;

    QColor m_color{Qt::white};
    QColor m_colorTo{Qt::white};
    bool m_gradient = false;

    qreal m_depth = 0.4;
    qreal m_fringe = 0.0;

    bool m_drawable = false;
};

}  // namespace lw::view
