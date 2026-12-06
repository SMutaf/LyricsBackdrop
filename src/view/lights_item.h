#pragma once

#include <QColor>
#include <QList>
#include <QQuickItem>
#include <QRectF>
#include <QtGlobal>

namespace lw::view {

// A concert rig seen through haze, lit for every pixel by one shader.
//
// The whole item is one quad. There is no geometry per beam and nothing
// moved by the processor: every pixel works out for itself how much of each
// shaft of light passes through it, how thick the smoke is there, how much
// of the wash and the spot reach it, and adds all of that to whatever is
// already on screen. What the processor hands over is a few dozen numbers a
// frame, which is the same cost for one head as for eight.
//
// Added rather than laid over, and held under a ceiling with a soft knee:
// where nothing is lit the wallpaper is untouched, and where everything is
// lit at once it still never goes past the cap, so the icons on top of it
// stay readable under a chorus.
//
// It needs a renderer that can run a shader of ours. Where there is none,
// whoever puts this on screen draws the quiet rig instead; this item draws
// nothing at all rather than something half right.
class LightsItem : public QQuickItem {
    Q_OBJECT

    // Every head as a flat list, seven numbers to one: where it hangs
    // across and down as shares of the item, where it is aimed in radians
    // from straight down, how bright it burns, and its colour as three.
    Q_PROPERTY(QList<qreal> beams READ beams WRITE setBeams NOTIFY lookChanged)

    // How wide a shaft is, in radians either side of its aim.
    Q_PROPERTY(qreal beamWidth READ beamWidth WRITE setBeamWidth NOTIFY lookChanged)

    // How far the heads are drawn onto one point by a drop, and below
    // nothing how far they are thrown open after it.
    Q_PROPERTY(qreal gather READ gather WRITE setGather NOTIFY lookChanged)

    // How much smoke, and how far it has drifted.
    Q_PROPERTY(qreal haze READ haze WRITE setHaze NOTIFY lookChanged)
    Q_PROPERTY(qreal hazeTravelled READ hazeTravelled WRITE setHazeTravelled NOTIFY lookChanged)

    // The wash from below, already multiplied by how much of it somebody
    // wants.
    Q_PROPERTY(qreal wash READ wash WRITE setWash NOTIFY lookChanged)
    Q_PROPERTY(QColor washColor READ washColor WRITE setWashColor NOTIFY lookChanged)

    // The follow-spot: how bright, in what colour, and the box it sits
    // behind, in the item's own pixels. An empty box puts no spot anywhere.
    Q_PROPERTY(qreal spot READ spot WRITE setSpot NOTIFY lookChanged)
    Q_PROPERTY(QColor spotColor READ spotColor WRITE setSpotColor NOTIFY lookChanged)
    Q_PROPERTY(QRectF spotBox READ spotBox WRITE setSpotBox NOTIFY lookChanged)

    // The blinder, already under the engine's ceiling.
    Q_PROPERTY(qreal flash READ flash WRITE setFlash NOTIFY lookChanged)

    // The brightest any pixel may be made, however much light piles up on
    // it.
    Q_PROPERTY(qreal cap READ cap WRITE setCap NOTIFY lookChanged)

    // Whether this machine can draw it at all, so that whoever puts it on
    // screen knows whether to draw the quiet rig instead.
    Q_PROPERTY(bool drawable READ drawable NOTIFY drawableChanged)

public:
    // The most heads the shader has room for.
    static constexpr int kMostBeams = 8;
    static constexpr int kNumbersPerBeam = 7;

    explicit LightsItem(QQuickItem* parent = nullptr);

    [[nodiscard]] QList<qreal> beams() const;
    void setBeams(const QList<qreal>& beams);

    [[nodiscard]] qreal beamWidth() const;
    void setBeamWidth(qreal width);

    [[nodiscard]] qreal gather() const;
    void setGather(qreal gather);

    [[nodiscard]] qreal haze() const;
    void setHaze(qreal haze);

    [[nodiscard]] qreal hazeTravelled() const;
    void setHazeTravelled(qreal travelled);

    [[nodiscard]] qreal wash() const;
    void setWash(qreal wash);

    [[nodiscard]] QColor washColor() const;
    void setWashColor(const QColor& color);

    [[nodiscard]] qreal spot() const;
    void setSpot(qreal spot);

    [[nodiscard]] QColor spotColor() const;
    void setSpotColor(const QColor& color);

    [[nodiscard]] QRectF spotBox() const;
    void setSpotBox(const QRectF& box);

    [[nodiscard]] qreal flash() const;
    void setFlash(qreal flash);

    [[nodiscard]] qreal cap() const;
    void setCap(qreal cap);

    [[nodiscard]] bool drawable() const;

    // How many heads the list holds, for a test to ask.
    [[nodiscard]] Q_INVOKABLE int beamCount() const;

    // Where a head is aimed once the drop's gathering has been applied, in
    // radians from straight down. Worked out here rather than in the engine
    // because where "one point" is depends on the shape of the screen.
    [[nodiscard]] Q_INVOKABLE qreal drawnAim(int beam) const;

signals:
    void lookChanged();
    void drawableChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) override;
    void itemChange(ItemChange change, const ItemChangeData& data) override;

private:
    void changed();

    QList<qreal> m_beams;
    qreal m_beamWidth = 0.09;
    qreal m_gather = 0.0;

    qreal m_haze = 0.6;
    qreal m_hazeTravelled = 0.0;

    qreal m_wash = 0.0;
    QColor m_washColor{Qt::blue};

    qreal m_spot = 0.0;
    QColor m_spotColor{Qt::white};
    QRectF m_spotBox;

    qreal m_flash = 0.0;
    qreal m_cap = 0.55;

    bool m_drawable = false;
};

}  // namespace lw::view
