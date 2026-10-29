#pragma once

#include <QColor>
#include <QList>
#include <QQuickItem>
#include <QString>
#include <QtGlobal>

namespace lw::view {

// A row of bars, drawn.
//
// All of them are one piece of geometry handed to the graphics card: a
// hundred and twenty-eight bars as a hundred and twenty-eight items would be
// a hundred and twenty-eight things for the scene graph to walk, lay out and
// batch, sixty times a second, for a row of rectangles.
//
// Nothing is worked out here but the drawing: how tall each bar is arrives
// already decided, and so does where its mark rests.
class SpectrumItem : public QQuickItem {
    Q_OBJECT

    // How tall each bar is, from nothing to full, and where its mark is.
    Q_PROPERTY(QList<qreal> levels READ levels WRITE setLevels NOTIFY levelsChanged)
    Q_PROPERTY(QList<qreal> peaks READ peaks WRITE setPeaks NOTIFY levelsChanged)

    // soft, pixel, line or dots.
    Q_PROPERTY(QString barStyle READ barStyle WRITE setBarStyle NOTIFY lookChanged)

    // How much of each bar's room the bar itself takes; the rest is the gap
    // beside it.
    Q_PROPERTY(qreal barWidth READ barWidth WRITE setBarWidth NOTIFY lookChanged)

    // The colour at the left and the colour at the right, which are the same
    // colour unless the row is a gradient.
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY lookChanged)

    // How much of the row is drawn upside down underneath it.
    Q_PROPERTY(qreal reflection READ reflection WRITE setReflection NOTIFY lookChanged)

    // Light around each bar: the same bar again, wider and fainter, behind
    // it. Nothing at all when it is zero.
    Q_PROPERTY(qreal glow READ glow WRITE setGlow NOTIFY lookChanged)

    // Whether the marks are drawn at all.
    Q_PROPERTY(bool peaksShown READ peaksShown WRITE setPeaksShown NOTIFY lookChanged)

public:
    // The smallest a bar may be drawn, so that a hundred and twenty-eight of
    // them across a screen is still a row rather than a smear.
    static constexpr qreal kThinnestBarPx = 1.0;

    explicit SpectrumItem(QQuickItem* parent = nullptr);

    [[nodiscard]] QList<qreal> levels() const;
    void setLevels(const QList<qreal>& levels);

    [[nodiscard]] QList<qreal> peaks() const;
    void setPeaks(const QList<qreal>& peaks);

    [[nodiscard]] QString barStyle() const;
    void setBarStyle(const QString& barStyle);

    [[nodiscard]] qreal barWidth() const;
    void setBarWidth(qreal barWidth);

    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);

    [[nodiscard]] QColor colorTo() const;
    void setColorTo(const QColor& color);

    [[nodiscard]] qreal reflection() const;
    void setReflection(qreal reflection);

    [[nodiscard]] qreal glow() const;
    void setGlow(qreal glow);

    [[nodiscard]] bool peaksShown() const;
    void setPeaksShown(bool shown);

signals:
    void levelsChanged();
    void lookChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) override;

private:
    QList<qreal> m_levels;
    QList<qreal> m_peaks;

    QString m_barStyle{QStringLiteral("soft")};
    qreal m_barWidth = 0.55;

    QColor m_color{Qt::white};
    QColor m_colorTo{Qt::white};

    qreal m_reflection = 0.35;
    qreal m_glow = 0.0;
    bool m_peaksShown = true;
};

}  // namespace lw::view
