#pragma once

#include <QSGGeometry>
#include <QSGMaterial>
#include <QSGMaterialShader>
#include <QtGlobal>

namespace lw::view {

// The shader the scene draws a row of bars with, and the geometry that feeds
// it.
//
// It replaces a shape built out of more triangles with a shape worked out for
// each pixel: a bar's rounded top is a curve rather than four steps, and the
// light around a bar is a falloff rather than a second, wider copy of it
// drawn behind. That is fewer triangles and a better picture, and it needs a
// graphics device able to run a shader at all — which is why what uses this
// also knows how to draw without it.

// One corner of a bar. The colour is straight rather than premultiplied: the
// shader is what decides how much of the pixel is covered, so it is also
// what has to do the multiplying.
struct BarVertex {
    float x = 0.0F;
    float y = 0.0F;

    uchar red = 0;
    uchar green = 0;
    uchar blue = 0;
    uchar alpha = 0;

    // Where this corner is in the row's own pixels: across from the middle
    // of the bar, and up from the floor of the row.
    float across = 0.0F;
    float up = 0.0F;

    // The piece being drawn: half its width, where it starts and ends up the
    // row, and how round its corners are. A negative corner rounds both ends
    // rather than only the top, which is what makes a dot a dot.
    float halfWide = 0.0F;
    float bottom = 0.0F;
    float top = 0.0F;
    float corner = 0.0F;

    // How tall the bar is standing, which is what the fade along it is
    // measured against. Negative where this is the reflection under the row,
    // which fades the other way and carries no light of its own.
    float fade = 0.0F;

    void set(qreal atX,
             qreal atY,
             uchar r,
             uchar g,
             uchar b,
             uchar a,
             qreal acrossPx,
             qreal upPx,
             qreal halfWidePx,
             qreal bottomPx,
             qreal topPx,
             qreal cornerPx,
             qreal standingPx);
};

[[nodiscard]] const QSGGeometry::AttributeSet& barAttributes();

// A row of bars, drawn by the graphics card.
class BarMaterial : public QSGMaterial {
public:
    BarMaterial();

    [[nodiscard]] QSGMaterialType* type() const override;
    [[nodiscard]] QSGMaterialShader* createShader(
        QSGRendererInterface::RenderMode mode) const override;
    [[nodiscard]] int compare(const QSGMaterial* other) const override;

    // How much light there is around each bar, how far it reaches in pixels,
    // and how much colour is left at the floor of a bar.
    float glow = 0.0F;
    float glowMargin = 0.0F;
    float fadeAtTheFloor = 0.35F;
};

}  // namespace lw::view
