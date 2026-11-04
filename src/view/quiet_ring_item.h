#pragma once

#include <QColor>
#include <QQuickPaintedItem>
#include <QtGlobal>

class QPainter;

namespace lw::view {

// The ring, for a machine that cannot run a shader of ours.
//
// Not a smaller number of particles: a hundred points of light drawn by a
// painter is a hundred points of light, not smoke, and it would cost a
// painter more than the real thing costs a graphics card. So it is the one
// thing a painter does well — a soft band of colour round a circle, painted
// once and left alone.
//
// It does not breathe and it does not answer the music. That is the honest
// version of the fallback: a still picture of what the ring is, rather than
// a worse copy of what it does.
class QuietRingItem : public QQuickPaintedItem {
    Q_OBJECT

    // The ring, as shares of the item's smaller side.
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY lookChanged)
    Q_PROPERTY(qreal band READ band WRITE setBand NOTIFY lookChanged)

    // The colour, and the colour it runs to round the ring.
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY lookChanged)
    Q_PROPERTY(bool gradient READ gradient WRITE setGradient NOTIFY lookChanged)

    // How bright the band is at its middle.
    Q_PROPERTY(qreal brightness READ brightness WRITE setBrightness NOTIFY lookChanged)

public:
    // How many steps the band is painted in. Enough that the fade across it
    // has no edge in it at any size this is drawn.
    static constexpr int kSteps = 24;

    explicit QuietRingItem(QQuickItem* parent = nullptr);

    [[nodiscard]] qreal radius() const;
    void setRadius(qreal radius);

    [[nodiscard]] qreal band() const;
    void setBand(qreal band);

    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);

    [[nodiscard]] QColor colorTo() const;
    void setColorTo(const QColor& color);

    [[nodiscard]] bool gradient() const;
    void setGradient(bool gradient);

    [[nodiscard]] qreal brightness() const;
    void setBrightness(qreal brightness);

    void paint(QPainter* painter) override;

signals:
    void lookChanged();

private:
    qreal m_radius = 0.26;
    qreal m_band = 0.08;

    QColor m_color{Qt::white};
    QColor m_colorTo{Qt::white};
    bool m_gradient = false;

    qreal m_brightness = 0.5;
};

}  // namespace lw::view
