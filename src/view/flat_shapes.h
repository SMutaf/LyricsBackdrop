#pragma once

#include <QSGGeometry>
#include <QtGlobal>

#include <vector>

class QSGNode;

namespace lw::view {

// A colour as light adds up, which is what lighting is reckoned in.
struct Tint {
    float red = 0.0F;
    float green = 0.0F;
    float blue = 0.0F;
};

[[nodiscard]] Tint blended(const Tint& from, const Tint& to, qreal share);

// Flat shapes in one piece of geometry: plain coloured triangles whose edge
// fades out over one pixel of the display, so that they are smooth without the
// window having to be, and without a shader of ours.
//
// Everything is in the pixels of the item that draws them, but for how large
// a pixel of the display is, which is said beforehand.
class FlatShapes {
public:
    struct Spot {
        qreal x = 0.0;
        qreal y = 0.0;
    };

    // One place along a band: how far it goes to each side there, and in what
    // colour. The colour is as a display has it, and not multiplied yet.
    struct Rib {
        Spot at;
        qreal wide = 0.0;
        Tint colour;
        qreal alpha = 1.0;
    };

    void start(qreal pixel);

    // A band through those places. What is thinner than a pixel is drawn a
    // pixel wide and that much fainter.
    void band(const std::vector<Rib>& ribs);

    // A soft dot, or a streak where `along` is longer than it is wide.
    void speck(const Spot& middle, const Spot& way, qreal along, qreal wide, const Tint& colour, qreal alpha);

    // All that is there so far once more behind itself, moved and black: the
    // shadow that a sheet of paper throws.
    void castShadow(const Spot& by, qreal dark);

    [[nodiscard]] bool isEmpty() const;
    [[nodiscard]] int corners() const;

    // Into a node of the scene, made if there is none yet.
    [[nodiscard]] QSGNode* into(QSGNode* node) const;

private:
    quint32 corner(qreal x, qreal y, const Tint& colour, qreal alpha);
    void triangle(quint32 a, quint32 b, quint32 c);

    std::vector<QSGGeometry::ColoredPoint2D> m_corners;
    std::vector<quint32> m_order;
    qreal m_pixel = 1.0;
};

}  // namespace lw::view
