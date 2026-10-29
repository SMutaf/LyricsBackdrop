#pragma once

#include <QColor>
#include <QList>
#include <QQuickItem>
#include <QString>
#include <QtGlobal>

namespace lw::view {

// Where the bars of a row sit across the width it was given.
//
// The row fills that width exactly: the first bar starts against one edge,
// the last ends against the other, and there is no part of a bar left over
// at either end. More bars therefore means thinner bars rather than a
// shorter row.
//
// It is here rather than inside the drawing so that the row a test measures
// and the row on the screen are laid out by the same arithmetic.
struct BarLayout {
    // How wide one bar is, and how much room is left between two of them.
    qreal barAcross = 0.0;
    qreal gapAcross = 0.0;

    // Where the middle of that bar is, measured from the left edge.
    [[nodiscard]] qreal middleOf(int bar) const;

    // Where its left and right edges are.
    [[nodiscard]] qreal leftOf(int bar) const;
    [[nodiscard]] qreal rightOf(int bar) const;
};

// That row, for a width, a number of bars, and how much of the room between
// two of them is the gap.
[[nodiscard]] BarLayout barLayout(qreal across, int bars, qreal gapRatio);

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

    // How much of the room between one bar and the next is the gap beside
    // it. The bars themselves are what is left, so more bars means thinner
    // bars rather than a shorter row.
    Q_PROPERTY(qreal gapRatio READ gapRatio WRITE setGapRatio NOTIFY lookChanged)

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

    [[nodiscard]] qreal gapRatio() const;
    void setGapRatio(qreal gapRatio);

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
    qreal m_gapRatio = 0.3;

    QColor m_color{Qt::white};
    QColor m_colorTo{Qt::white};

    qreal m_reflection = 0.35;
    qreal m_glow = 0.0;
    bool m_peaksShown = true;

    // Which way the row was drawn last time. A change of way is a change of
    // material and of the shape of a vertex, so the node has to be built
    // again rather than filled in.
    bool m_shaded = false;
};

}  // namespace lw::view
