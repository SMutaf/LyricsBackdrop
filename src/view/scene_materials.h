#pragma once

#include <QSGGeometry>
#include <QSGMaterial>
#include <QSGMaterialShader>
#include <QtGlobal>

namespace lw::view {

// The shaders the scene draws its own shapes with, and the geometry that
// feeds them.
//
// Both of these replace a shape built out of more triangles with a shape
// worked out for each pixel: a bar's rounded top is a curve rather than four
// steps, and the light around a bar or a string is a falloff rather than a
// second, wider copy of it drawn behind. That is fewer triangles and a
// better picture, and it is the only thing here that needs a graphics device
// able to run a shader at all — which is why everything that uses these also
// knows how to draw without them.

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

// One corner of a string's ribbon.
struct StringVertex {
    float x = 0.0F;
    float y = 0.0F;

    uchar red = 0;
    uchar green = 0;
    uchar blue = 0;
    uchar alpha = 0;

    // How far across the ribbon this corner is from the middle of the
    // string, in pixels; how thick the string is there; and how much light
    // this string is carrying, which is its own because a string swinging
    // harder is lit brighter than the ones beside it.
    float across = 0.0F;
    float halfThick = 0.0F;
    float lit = 0.0F;

    void set(qreal atX,
             qreal atY,
             uchar r,
             uchar g,
             uchar b,
             uchar a,
             qreal acrossPx,
             qreal halfThickPx,
             qreal litHere);
};

[[nodiscard]] const QSGGeometry::AttributeSet& stringAttributes();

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

// A set of strings, the same way.
class StringMaterial : public QSGMaterial {
public:
    StringMaterial();

    [[nodiscard]] QSGMaterialType* type() const override;
    [[nodiscard]] QSGMaterialShader* createShader(
        QSGRendererInterface::RenderMode mode) const override;
    [[nodiscard]] int compare(const QSGMaterial* other) const override;

    // How far the light around a string reaches, in pixels. How bright it
    // is rides with each string instead, because it is not the same for all
    // of them.
    float glowWidth = 0.0F;
};

}  // namespace lw::view
