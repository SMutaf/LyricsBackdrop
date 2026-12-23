#pragma once

#include <QColor>
#include <QList>
#include <QQuickItem>
#include <QString>
#include <QtGlobal>

#include <vector>

namespace lw::view {

// Between two colours, as saturated as they are: mixed straight, cyan and
// pink meet in a grey lilac, and light that colour reads as dust.
[[nodiscard]] QColor lightBetween(const QColor& a, const QColor& b, qreal t);

// A row of the spectrum drawn as light rather than as paint.
//
// The plain bars draw opaque shapes, which over a photograph look cut out
// and stuck on. These looks add their colour to what is under them
// instead, the way light does, so that over a dark wallpaper they glow and
// over a light one they tint, and a quiet bar is nearly not there.
//
//  - neon: thin bars that are brightest at the top and fade to the floor,
//    each with a soft halo either side and a faint reflection under it.
//  - led: each bar a column of small lamps, lit from the floor up, warming
//    towards the top, the unlit ones a ghost of themselves.
//  - wave: one smooth line through the tops of the bars, glowing, with
//    light falling from it to the floor and a shorter mirror under it.
//  - curtain: columns of light hanging from above the row, brighter and
//    lower the louder their part of the song.
//
// Everything is coloured triangles; adding is done by handing the scene
// graph premultiplied colours with no coverage, which its ordinary blending
// turns into addition. No shader of ours, so it draws on every machine.
class SpectrumLightItem : public QQuickItem {
    Q_OBJECT

    Q_PROPERTY(QList<qreal> levels READ levels WRITE setLevels NOTIFY levelsChanged)
    Q_PROPERTY(QList<qreal> peaks READ peaks WRITE setPeaks NOTIFY levelsChanged)

    // neon, led, wave or curtain.
    Q_PROPERTY(QString look READ look WRITE setLook NOTIFY lookChanged)

    Q_PROPERTY(qreal gapRatio READ gapRatio WRITE setGapRatio NOTIFY lookChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY lookChanged)
    Q_PROPERTY(qreal reflection READ reflection WRITE setReflection NOTIFY lookChanged)
    Q_PROPERTY(qreal glow READ glow WRITE setGlow NOTIFY lookChanged)
    Q_PROPERTY(bool peaksShown READ peaksShown WRITE setPeaksShown NOTIFY lookChanged)

public:
    explicit SpectrumLightItem(QQuickItem* parent = nullptr);

    [[nodiscard]] QList<qreal> levels() const;
    void setLevels(const QList<qreal>& levels);
    [[nodiscard]] QList<qreal> peaks() const;
    void setPeaks(const QList<qreal>& peaks);
    [[nodiscard]] QString look() const;
    void setLook(const QString& look);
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
    QString m_look = QStringLiteral("neon");
    qreal m_gapRatio = 0.3;
    QColor m_color{QStringLiteral("#ffffff")};
    QColor m_colorTo{QStringLiteral("#7bd0ff")};
    qreal m_reflection = 0.35;
    qreal m_glow = 0.5;
    bool m_peaksShown = false;
};

}  // namespace lw::view
