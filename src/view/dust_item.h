#pragma once

#include "view/flat_shapes.h"

#include <QColor>
#include <QQuickItem>
#include <QtGlobal>

namespace lw::view {

// The dust that a jet of smoke throws out ahead of itself: streaks while it
// flies, specks once time is held back.
//
// Where each of them is follows from the jet's own time, so that it is wound in
// again with the smoke. See screen_smoke.frag for the jet; this has its mouth
// and its way from there.
class DustItem : public QQuickItem {
    Q_OBJECT

    // How far the jet has got, in its seconds, and how fast that goes now.
    Q_PROPERTY(qreal time READ time WRITE setTime NOTIFY changed)
    Q_PROPERTY(qreal rate READ rate WRITE setRate NOTIFY changed)

    // How near it is all seen from.
    Q_PROPERTY(qreal zoom READ zoom WRITE setZoom NOTIFY changed)

    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)

    // How large a pixel of the display is in this item's.
    Q_PROPERTY(qreal pixel READ pixel WRITE setPixel NOTIFY changed)

public:
    static constexpr int kSpecks = 520;

    explicit DustItem(QQuickItem* parent = nullptr);

    [[nodiscard]] qreal time() const;
    void setTime(qreal time);
    [[nodiscard]] qreal rate() const;
    void setRate(qreal rate);
    [[nodiscard]] qreal zoom() const;
    void setZoom(qreal zoom);
    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);
    [[nodiscard]] qreal pixel() const;
    void setPixel(qreal pixel);

signals:
    void changed();

protected:
    QSGNode* updatePaintNode(QSGNode* node, UpdatePaintNodeData* data) override;

private:
    qreal m_time = 0.0;
    qreal m_rate = 0.0;
    qreal m_zoom = 1.0;
    QColor m_color{Qt::white};
    qreal m_pixel = 1.0;
    FlatShapes m_shapes;
};

}  // namespace lw::view
