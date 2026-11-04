#pragma once

#include <QColor>
#include <QQuickItem>
#include <QtGlobal>

namespace lw::view {

// A ring of smoke, drawn as thousands of soft points of light added together.
//
// All of them are one piece of geometry handed to the graphics card, written
// once: where each particle belongs never changes, and where it ends up is
// worked out as it is drawn from where it belongs, how far the wandering has
// travelled and what the music is doing. That is why forty thousand cost the
// processor what four thousand cost it — the processor does not move them.
//
// It needs a renderer that can run a shader of ours. Where there is none,
// whoever puts this on screen draws the quiet ring instead; this item draws
// nothing at all rather than something half right.
class RingItem : public QQuickItem {
    Q_OBJECT

    // How many particles. Changing it is the one thing here that writes the
    // geometry again.
    Q_PROPERTY(int count READ count WRITE setCount NOTIFY shapeChanged)

    // The ring, as shares of the item's smaller side: how far out it sits,
    // and how wide the band of smoke around it is.
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY shapeChanged)
    Q_PROPERTY(qreal band READ band WRITE setBand NOTIFY shapeChanged)

    // What the music is doing to it, which arrives already worked out.
    Q_PROPERTY(qreal swell READ swell WRITE setSwell NOTIFY movedChanged)
    Q_PROPERTY(qreal spread READ spread WRITE setSpread NOTIFY movedChanged)
    Q_PROPERTY(qreal drift READ drift WRITE setDrift NOTIFY movedChanged)

    // How far the smoke wanders from the ring at all, and how big one
    // particle is drawn, in pixels of the screen.
    Q_PROPERTY(qreal wander READ wander WRITE setWander NOTIFY movedChanged)
    Q_PROPERTY(qreal grain READ grain WRITE setGrain NOTIFY movedChanged)

    // How much light one particle carries. Small, because thousands of them
    // are added together.
    Q_PROPERTY(qreal brightness READ brightness WRITE setBrightness NOTIFY movedChanged)

    // The colour, and the colour it runs to round the ring.
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY movedChanged)
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY movedChanged)
    Q_PROPERTY(bool gradient READ gradient WRITE setGradient NOTIFY movedChanged)

    // Whether this machine can draw it at all, so that whoever puts it on
    // screen knows whether to draw the quiet ring instead.
    Q_PROPERTY(bool drawable READ drawable NOTIFY drawableChanged)

public:
    // The most particles a ring is ever asked for, which is what bounds how
    // much geometry one of these can ever want.
    static constexpr int kMostParticles = 40000;

    explicit RingItem(QQuickItem* parent = nullptr);

    [[nodiscard]] int count() const;
    void setCount(int count);

    [[nodiscard]] qreal radius() const;
    void setRadius(qreal radius);

    [[nodiscard]] qreal band() const;
    void setBand(qreal band);

    [[nodiscard]] qreal swell() const;
    void setSwell(qreal swell);

    [[nodiscard]] qreal spread() const;
    void setSpread(qreal spread);

    [[nodiscard]] qreal drift() const;
    void setDrift(qreal drift);

    [[nodiscard]] qreal wander() const;
    void setWander(qreal wander);

    [[nodiscard]] qreal grain() const;
    void setGrain(qreal grain);

    [[nodiscard]] qreal brightness() const;
    void setBrightness(qreal brightness);

    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);

    [[nodiscard]] QColor colorTo() const;
    void setColorTo(const QColor& color);

    [[nodiscard]] bool gradient() const;
    void setGradient(bool gradient);

    [[nodiscard]] bool drawable() const;

signals:
    void shapeChanged();
    void movedChanged();
    void drawableChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) override;
    void itemChange(ItemChange change, const ItemChangeData& data) override;

private:
    int m_count = 12000;

    qreal m_radius = 0.26;
    qreal m_band = 0.08;

    qreal m_swell = 0.0;
    qreal m_spread = 0.0;
    qreal m_drift = 0.0;

    qreal m_wander = 1.0;
    qreal m_grain = 2.0;
    qreal m_brightness = 0.08;

    QColor m_color{Qt::white};
    QColor m_colorTo{Qt::white};
    bool m_gradient = false;

    // What the geometry was last written for. Writing it again is the one
    // expensive thing here, so it is only done when one of these changed.
    int m_writtenFor = 0;
    qreal m_writtenWide = 0.0;
    qreal m_writtenTall = 0.0;
    qreal m_writtenRadius = -1.0;
    qreal m_writtenBand = -1.0;

    bool m_drawable = false;
};

}  // namespace lw::view
