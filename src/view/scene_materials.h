#pragma once

#include <QSGGeometry>
#include <QSGMaterial>
#include <QSGMaterialShader>
#include <QtGlobal>

namespace lw::view {

// Lays what a shader draws on the scene as light, added to what is under
// it, rather than over it as paint, when `additive` is set; leaves the
// renderer's own blending alone when not. For shaders whose colour is
// premultiplied, which is every one here. Light added to light gets
// brighter, where paint over paint only ever covers: that is what lets
// crossing beams burn where they cross.
//
// Called from a shader's updateGraphicsPipelineState, which only runs for a
// shader that set UpdatesGraphicsPipelineState.
bool blendAsLight(QSGMaterialShader::GraphicsPipelineState* state, bool additive);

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

// One corner of one particle of a ring.
//
// What is stored is where the particle belongs and what makes it its own.
// Where it actually ends up is worked out as it is drawn, every frame, from
// where it belongs and how far the wandering has travelled — so this is
// written once, when the ring changes size or count, and not again.
struct RingVertex {
    // Where it belongs, in the item's own pixels.
    float x = 0.0F;
    float y = 0.0F;

    // Where it sits round the ring, from nothing to one; how far across the
    // band it is, from minus one to one; a phase of its own, so that two
    // particles in the same place do not wander as one; and how big it is
    // drawn.
    float turn = 0.0F;
    float across = 0.0F;
    float phase = 0.0F;
    float size = 0.0F;

    // Which corner of the particle's quad this is.
    float cornerX = 0.0F;
    float cornerY = 0.0F;

    void set(qreal atX,
             qreal atY,
             qreal turnRound,
             qreal acrossBand,
             qreal ownPhase,
             qreal ownSize,
             qreal quadX,
             qreal quadY);
};

[[nodiscard]] const QSGGeometry::AttributeSet& ringAttributes();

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

    // Added to the scene as light rather than laid over it.
    bool additive = false;
};

// A ring of smoke, the same way.
//
// Everything that changes from one frame to the next is here rather than in
// the geometry, which is the whole reason a ring of forty thousand costs
// what a ring of four thousand costs.
class RingMaterial : public QSGMaterial {
public:
    RingMaterial();

    [[nodiscard]] QSGMaterialType* type() const override;
    [[nodiscard]] QSGMaterialShader* createShader(
        QSGRendererInterface::RenderMode mode) const override;
    [[nodiscard]] int compare(const QSGMaterial* other) const override;

    // The ring itself, in the item's own pixels.
    float radius = 0.0F;
    float band = 0.0F;
    float centreX = 0.0F;
    float centreY = 0.0F;

    // What the music is doing to it.
    float swell = 0.0F;
    float spread = 0.0F;
    float drift = 0.0F;

    // How far the smoke wanders at all, how big one particle is, and how
    // much light one of them carries.
    float wander = 1.0F;
    float grain = 2.0F;
    float brightness = 0.08F;

    // The colour, and the colour it runs to round the ring where it runs to
    // one at all.
    float red = 1.0F;
    float green = 1.0F;
    float blue = 1.0F;
    float alpha = 1.0F;

    float redTo = 1.0F;
    float greenTo = 1.0F;
    float blueTo = 1.0F;
    float alphaTo = 1.0F;

    float gradient = 0.0F;
};

}  // namespace lw::view
