#pragma once

#include <QColor>
#include <QQuickItem>
#include <QVariantList>
#include <QtGlobal>

namespace lw::view {

// Strings, drawn.
//
// A line this thin cannot be drawn as a rectangle and cannot be drawn as a
// polygon with hard edges: at one and a half pixels wide, the edge is most
// of the line. So each string is built as a ribbon whose middle is the
// colour and whose edges are the same colour at no opacity at all. The
// graphics card fades between them, which is both the smoothing and, with
// a second much wider ribbon under it, the glow.
//
// It is geometry rather than a shader because it has to work on any machine
// this runs on, including one whose Qt was installed without the tools to
// compile a shader. A ribbon of a few hundred triangles costs a graphics
// card nothing.
//
// Nothing is worked out here but the drawing: what shape each string is in
// arrives already decided.
class StringsItem : public QQuickItem {
    Q_OBJECT

    // One entry per string: how far it swings, how faint it is, how much
    // is moving in it, and what colour it is. The wave itself is shared,
    // which is what makes a set of strings one thing rather than several.
    Q_PROPERTY(QVariantList strings READ strings WRITE setStrings NOTIFY stringsChanged)

    // How many waves fit across the set.
    Q_PROPERTY(qreal waves READ waves WRITE setWaves NOTIFY lookChanged)

    // One colour per string, which is where every way of colouring a set
    // ends up: white, one colour, a soft palette, or one borrowed from the
    // album art or the wallpaper.
    Q_PROPERTY(QVariantList colours READ colours WRITE setColours NOTIFY lookChanged)

    // The far end of a gradient along each string. Drawn only when there
    // is one to draw.
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY lookChanged)
    Q_PROPERTY(bool gradient READ gradient WRITE setGradient NOTIFY lookChanged)

    // Added to the scene as light rather than laid over it.
    Q_PROPERTY(bool additive READ additive WRITE setAdditive NOTIFY lookChanged)

    // Between one string and the next, as a fraction of the screen height.
    Q_PROPERTY(qreal gap READ gap WRITE setGap NOTIFY lookChanged)

    // The thickness and the glow are given in pixels of a usual screen and
    // scaled from there, because they are judged by eye.
    Q_PROPERTY(qreal thicknessPx READ thicknessPx WRITE setThicknessPx NOTIFY lookChanged)
    Q_PROPERTY(qreal glowWidthPx READ glowWidthPx WRITE setGlowWidthPx NOTIFY lookChanged)
    Q_PROPERTY(qreal glow READ glow WRITE setGlow NOTIFY lookChanged)

    // The screen this is drawn on, which is what those pixels are of.
    Q_PROPERTY(qreal screenHeight READ screenHeight WRITE setScreenHeight NOTIFY lookChanged)

public:
    // What a pixel of thickness means: the height of the screen it was
    // chosen on.
    static constexpr qreal kReferenceHeight = 1080.0;

    explicit StringsItem(QQuickItem* parent = nullptr);

    [[nodiscard]] QVariantList strings() const;
    void setStrings(const QVariantList& strings);

    [[nodiscard]] qreal waves() const;
    void setWaves(qreal waves);

    [[nodiscard]] QVariantList colours() const;
    void setColours(const QVariantList& colours);

    [[nodiscard]] QColor colorTo() const;
    void setColorTo(const QColor& color);

    [[nodiscard]] bool gradient() const;
    void setGradient(bool gradient);

    [[nodiscard]] bool additive() const {
        return m_additive;
    }
    void setAdditive(bool additive) {
        if (m_additive == additive) {
            return;
        }
        m_additive = additive;
        emit lookChanged();
        update();
    }

    [[nodiscard]] qreal gap() const;
    void setGap(qreal gap);

    [[nodiscard]] qreal thicknessPx() const;
    void setThicknessPx(qreal thickness);

    [[nodiscard]] qreal glowWidthPx() const;
    void setGlowWidthPx(qreal width);

    [[nodiscard]] qreal glow() const;
    void setGlow(qreal glow);

    [[nodiscard]] qreal screenHeight() const;
    void setScreenHeight(qreal height);

signals:
    void stringsChanged();
    void lookChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) override;

private:
    bool m_additive = false;
    QVariantList m_strings;
    qreal m_waves = 10.0;

    QVariantList m_colours;
    QColor m_colorTo{Qt::white};
    bool m_gradient = false;

    qreal m_gap = 0.013;
    qreal m_thicknessPx = 1.8;
    qreal m_glowWidthPx = 14.0;
    qreal m_glow = 0.45;
    qreal m_screenHeight = kReferenceHeight;

    // Which way the set was drawn last time. A change of way is a change of
    // material and of the shape of a vertex, so the node has to be built
    // again rather than filled in.
    bool m_shaded = false;
};

}  // namespace lw::view
