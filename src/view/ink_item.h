#pragma once

#include <QColor>
#include <QPointF>
#include <QQuickRhiItem>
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

    // How long the strands are, as how little of the sheet is washed away
    // each frame.
    Q_PROPERTY(qreal trail READ trail WRITE setTrail NOTIFY lookChanged)

    // How big one mark is and how much ink it carries.
    Q_PROPERTY(qreal grain READ grain WRITE setGrain NOTIFY lookChanged)
    Q_PROPERTY(qreal strength READ strength WRITE setStrength NOTIFY lookChanged)

    // What the music is doing, which arrives already worked out.
    Q_PROPERTY(qreal burst READ burst WRITE setBurst NOTIFY movedChanged)
    Q_PROPERTY(qreal flow READ flow WRITE setFlow NOTIFY movedChanged)
    Q_PROPERTY(qreal turbulence READ turbulence WRITE setTurbulence NOTIFY movedChanged)
    Q_PROPERTY(qreal detail READ detail WRITE setDetail NOTIFY movedChanged)
    Q_PROPERTY(qreal travelled READ travelled WRITE setTravelled NOTIFY movedChanged)
    Q_PROPERTY(QPointF core READ core WRITE setCore NOTIFY movedChanged)

    // The paper and the ink on it.
    Q_PROPERTY(QColor paper READ paper WRITE setPaper NOTIFY lookChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY lookChanged)
    Q_PROPERTY(bool gradient READ gradient WRITE setGradient NOTIFY lookChanged)

    // How much the faint strands are softened, and how far the wet edge is
    // pulled apart. Either can be nothing.
    Q_PROPERTY(qreal depth READ depth WRITE setDepth NOTIFY lookChanged)
    Q_PROPERTY(qreal fringe READ fringe WRITE setFringe NOTIFY lookChanged)

    // Whether this machine can run the simulation at all.
    Q_PROPERTY(bool drawable READ drawable NOTIFY drawableChanged)

public:
    // The most filaments ever asked for, which bounds how big the state
    // can get. A square of texels holds them, so it is a square number.
    static constexpr int kMostParticles = 65536;

    // How long a filament lives, in units of how far the flow has
    // travelled. Long enough to draw a tendril, short enough that the
    // sheet is always being refilled from the core.
    static constexpr qreal kLife = 2.6;

    explicit InkItem(QQuickItem* parent = nullptr);
    ~InkItem() override;

    [[nodiscard]] int count() const;
    void setCount(int count);

    [[nodiscard]] qreal trail() const;
    void setTrail(qreal trail);

    [[nodiscard]] qreal grain() const;
    void setGrain(qreal grain);

    [[nodiscard]] qreal strength() const;
    void setStrength(qreal strength);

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

    [[nodiscard]] QColor paper() const;
    void setPaper(const QColor& paper);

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

    qreal m_trail = 0.5;
    qreal m_grain = 0.004;
    qreal m_strength = 0.25;

    qreal m_burst = 0.0;
    qreal m_flow = 0.0;
    qreal m_turbulence = 0.0;
    qreal m_detail = 0.0;
    qreal m_travelled = 0.0;
    QPointF m_core;

    QColor m_paper{Qt::white};
    QColor m_color{Qt::black};
    QColor m_colorTo{Qt::black};
    bool m_gradient = false;

    qreal m_depth = 0.4;
    qreal m_fringe = 0.0;

    bool m_drawable = false;
};

}  // namespace lw::view
