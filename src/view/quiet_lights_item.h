#pragma once

#include <QColor>
#include <QQuickPaintedItem>
#include <QtGlobal>

class QPainter;

namespace lw::view {

// The rig, for a machine that cannot run a shader of ours.
//
// A painter cannot do haze. It can paint a few soft wedges of colour and a
// glow along the bottom, once, and leave them alone -- which is what this is:
// a still picture of a lit stage, rather than a worse copy of a moving one.
// Painting the beams again every frame as they swept would cost a painter
// more than the real thing costs a graphics card, and it would still look
// like torches.
//
// It does not sweep and it does not flash. Nobody is owed a blinder from the
// fallback.
class QuietLightsItem : public QQuickPaintedItem {
    Q_OBJECT

    // How many heads, laid out the way the real rig hangs them, and how wide
    // each shaft is in radians either side of its aim.
    Q_PROPERTY(int count READ count WRITE setCount NOTIFY lookChanged)
    Q_PROPERTY(qreal beamWidth READ beamWidth WRITE setBeamWidth NOTIFY lookChanged)

    // The beams' colour and the wash's.
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)
    Q_PROPERTY(QColor washColor READ washColor WRITE setWashColor NOTIFY lookChanged)

    // How much of the wash, and how bright the brightest of it is.
    Q_PROPERTY(qreal wash READ wash WRITE setWash NOTIFY lookChanged)
    Q_PROPERTY(qreal brightness READ brightness WRITE setBrightness NOTIFY lookChanged)

public:
    // How many heads it will paint at most, the same as the real rig.
    static constexpr int kMostBeams = 8;

    explicit QuietLightsItem(QQuickItem* parent = nullptr);

    [[nodiscard]] int count() const;
    void setCount(int count);

    [[nodiscard]] qreal beamWidth() const;
    void setBeamWidth(qreal width);

    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);

    [[nodiscard]] QColor washColor() const;
    void setWashColor(const QColor& color);

    [[nodiscard]] qreal wash() const;
    void setWash(qreal wash);

    [[nodiscard]] qreal brightness() const;
    void setBrightness(qreal brightness);

    void paint(QPainter* painter) override;

signals:
    void lookChanged();

private:
    void repaint();

    int m_count = 4;
    qreal m_beamWidth = 0.09;

    QColor m_color{QStringLiteral("#8fb8ff")};
    QColor m_washColor{QStringLiteral("#3a4cff")};

    qreal m_wash = 0.5;
    qreal m_brightness = 0.4;
};

}  // namespace lw::view
