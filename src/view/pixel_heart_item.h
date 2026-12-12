#pragma once

#include <QColor>
#include <QList>
#include <QQuickItem>

namespace lw::view {

// A pixel heart, drawn.
//
// What it is handed is a list of squares worked out elsewhere (see
// style::PixelHeart): where each is from the heart's middle and how big,
// in the heart's own pixels, which of four shades it is, and how much of
// it is there. This turns those into squares on the screen, every edge on
// a whole screen pixel so nothing is ever blurred, in one batch of
// triangles coloured per corner.
//
// One colour is given, the body's. The outline, the shadow and the
// highlight are made from it, the way a pixel artist picks a ramp: the
// outline much darker and a little warmer, the shadow between, the
// highlight towards white.
class PixelHeartItem : public QQuickItem {
    Q_OBJECT

    Q_PROPERTY(QList<qreal> squares READ squares WRITE setSquares NOTIFY squaresChanged)

    // How many screen pixels one pixel of the heart is.
    Q_PROPERTY(qreal pixelSize READ pixelSize WRITE setPixelSize NOTIFY squaresChanged)

    // Where the heart's middle is, in this item.
    Q_PROPERTY(QPointF middle READ middle WRITE setMiddle NOTIFY squaresChanged)

    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)

    // How bright the outline flashes on a kick, nought to one: it goes
    // towards the highlight.
    Q_PROPERTY(qreal flash READ flash WRITE setFlash NOTIFY colorChanged)

public:
    explicit PixelHeartItem(QQuickItem* parent = nullptr);

    [[nodiscard]] QList<qreal> squares() const;
    void setSquares(const QList<qreal>& squares);

    [[nodiscard]] qreal pixelSize() const;
    void setPixelSize(qreal pixelSize);

    [[nodiscard]] QPointF middle() const;
    void setMiddle(QPointF middle);

    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);

    [[nodiscard]] qreal flash() const;
    void setFlash(qreal flash);

    // The four shades made from one colour: outline, body, shadow,
    // highlight, in that order.
    [[nodiscard]] static QList<QColor> shadesOf(const QColor& body);

signals:
    void squaresChanged();
    void colorChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) override;

private:
    QList<qreal> m_squares;
    qreal m_pixelSize = 8.0;
    QPointF m_middle;
    QColor m_color{QStringLiteral("#ffffff")};
    qreal m_flash = 0.0;
};

}  // namespace lw::view
