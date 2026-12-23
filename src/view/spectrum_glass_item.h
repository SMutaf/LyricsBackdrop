#pragma once

#include <QColor>
#include <QList>
#include <QQuickItem>
#include <QVector4D>
#include <QtGlobal>

namespace lw::view {

// A row of the spectrum as bars of coloured glass, lit from inside by the
// song: the spectrum's `glass` look.
//
// Each bar is a quad whose shape, shading and gleam a shader of ours works
// out for each pixel, and behind the row the light it throws on the wall is
// drawn the same way, a quad for every few bars. There is no plainer way of
// drawing glass, so where the renderer runs no shaders of ours whoever uses
// this shows another look instead.
class SpectrumGlassItem : public QQuickItem {
    Q_OBJECT

    Q_PROPERTY(QList<qreal> levels READ levels WRITE setLevels NOTIFY levelsChanged)

    // What the drums are doing: x the kick as it dies away, y how many
    // seconds ago it struck, z the hi-hat, and w a clock in seconds.
    Q_PROPERTY(QVector4D drums READ drums WRITE setDrums NOTIFY levelsChanged)

    Q_PROPERTY(qreal gapRatio READ gapRatio WRITE setGapRatio NOTIFY lookChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY lookChanged)
    Q_PROPERTY(qreal glow READ glow WRITE setGlow NOTIFY lookChanged)

    // How light the wallpaper is, from black to white: over a light one the
    // row deepens the wall where over a dark one it lights it.
    Q_PROPERTY(qreal wallLight READ wallLight WRITE setWallLight NOTIFY lookChanged)

    // How tall the screen is, which is what the reach of the light and the
    // softness of the shadows are measured against.
    Q_PROPERTY(qreal screenHeight READ screenHeight WRITE setScreenHeight NOTIFY lookChanged)

public:
    // As many lights as are thrown on the wall, however many bars there are:
    // each covers a good part of the row, so one for every bar of a full row
    // would paint the wall thirty times over.
    static constexpr int kMostLights = 64;

    explicit SpectrumGlassItem(QQuickItem* parent = nullptr);

    [[nodiscard]] QList<qreal> levels() const;
    void setLevels(const QList<qreal>& levels);
    [[nodiscard]] QVector4D drums() const;
    void setDrums(const QVector4D& drums);
    [[nodiscard]] qreal gapRatio() const;
    void setGapRatio(qreal gapRatio);
    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);
    [[nodiscard]] QColor colorTo() const;
    void setColorTo(const QColor& color);
    [[nodiscard]] qreal glow() const;
    void setGlow(qreal glow);
    [[nodiscard]] qreal wallLight() const;
    void setWallLight(qreal light);
    [[nodiscard]] qreal screenHeight() const;
    void setScreenHeight(qreal height);

signals:
    void levelsChanged();
    void lookChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) override;

private:
    QList<qreal> m_levels;
    QVector4D m_drums{0.0F, 10.0F, 0.0F, 0.0F};
    qreal m_gapRatio = 0.26;
    QColor m_color{QStringLiteral("#ffffff")};
    QColor m_colorTo{QStringLiteral("#ffffff")};
    qreal m_glow = 0.35;
    qreal m_wallLight = 0.0;
    qreal m_screenHeight = 1080.0;
};

}  // namespace lw::view
