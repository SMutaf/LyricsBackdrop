#pragma once

#include <QColor>
#include <QQuickPaintedItem>
#include <QtGlobal>

class QPainter;

namespace lw::view {

// The ink, for a machine that cannot run the simulation.
//
// Not fewer filaments: a few hundred strokes drawn by a painter every frame
// costs a painter more than sixty thousand cost a graphics card, and what
// it draws is strokes rather than ink. So it is a still picture instead —
// a dark core with a few long strands curling away from it, painted once
// and left alone.
//
// It does not flow and it does not answer the music. That is the honest
// version of the fallback: a picture of what the ink is, rather than a
// stuttering copy of what it does.
class QuietInkItem : public QQuickPaintedItem {
    Q_OBJECT

    // The paper and the ink on it.
    Q_PROPERTY(QColor paper READ paper WRITE setPaper NOTIFY lookChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY lookChanged)
    Q_PROPERTY(bool gradient READ gradient WRITE setGradient NOTIFY lookChanged)

    // How dense the core is, and how far the strands reach from it.
    Q_PROPERTY(qreal strength READ strength WRITE setStrength NOTIFY lookChanged)
    Q_PROPERTY(qreal reach READ reach WRITE setReach NOTIFY lookChanged)

public:
    // How many strands are drawn, and how many steps each is made of. Few
    // enough that this costs a painter nothing, because it is painted on a
    // machine that has nothing to spare.
    static constexpr int kStrands = 46;
    static constexpr int kStepsPerStrand = 26;

    // And how dense the core is painted, in rings.
    static constexpr int kCoreRings = 18;

    explicit QuietInkItem(QQuickItem* parent = nullptr);

    [[nodiscard]] QColor paper() const;
    void setPaper(const QColor& paper);

    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);

    [[nodiscard]] QColor colorTo() const;
    void setColorTo(const QColor& color);

    [[nodiscard]] bool gradient() const;
    void setGradient(bool gradient);

    [[nodiscard]] qreal strength() const;
    void setStrength(qreal strength);

    [[nodiscard]] qreal reach() const;
    void setReach(qreal reach);

    void paint(QPainter* painter) override;

signals:
    void lookChanged();

private:
    QColor m_paper{Qt::white};
    QColor m_color{Qt::black};
    QColor m_colorTo{Qt::black};
    bool m_gradient = false;

    qreal m_strength = 0.6;
    qreal m_reach = 0.42;
};

}  // namespace lw::view
