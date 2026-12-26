#pragma once

#include <QPointF>
#include <QQuickRhiItem>
#include <QVector4D>
#include <QtGlobal>

namespace lw::view {

// A statue made of leaves, turned as it is asked to be. See Statue for what she is.
//
// Drawn by the graphics card itself, because what hides the leaves on her far side is the
// depth of the body under them. She is drawn without colour: red is how light she is there,
// and alpha how much of her there is, with the light already multiplied by it. Whoever
// shows her gives her the colours.
class StatueItem : public QQuickRhiItem {
    Q_OBJECT

    // How far she is turned about herself, in radians, and the wind in her cloth: what time
    // it is for it, in seconds, and how much of it there is, from nothing to one.
    Q_PROPERTY(qreal turned READ turned WRITE setTurned NOTIFY changed)
    Q_PROPERTY(qreal time READ time WRITE setTime NOTIFY changed)
    Q_PROPERTY(qreal wind READ wind WRITE setWind NOTIFY changed)

    // How high she is and where her middle is, in this item.
    Q_PROPERTY(qreal unit READ unit WRITE setUnit NOTIFY changed)
    Q_PROPERTY(QPointF middle READ middle WRITE setMiddle NOTIFY changed)

    // How she is looked at, for whoever puts something else in the same room: how far off
    // the display is, the sine and the cosine of how far down one looks, and the height in
    // the middle of it, all in heights of hers.
    Q_PROPERTY(QVector4D eye READ eye CONSTANT)

public:
    explicit StatueItem(QQuickItem* parent = nullptr);

    [[nodiscard]] qreal turned() const;
    void setTurned(qreal turned);
    [[nodiscard]] qreal time() const;
    void setTime(qreal time);
    [[nodiscard]] qreal wind() const;
    void setWind(qreal wind);
    [[nodiscard]] qreal unit() const;
    void setUnit(qreal unit);
    [[nodiscard]] QPointF middle() const;
    void setMiddle(const QPointF& middle);
    [[nodiscard]] QVector4D eye() const;

signals:
    void changed();

protected:
    QQuickRhiItemRenderer* createRenderer() override;

private:
    void set(qreal& own, qreal value);

    qreal m_turned = 0.0;
    qreal m_time = 0.0;
    qreal m_wind = 0.0;
    qreal m_unit = 1.0;
    QPointF m_middle;
};

}  // namespace lw::view
