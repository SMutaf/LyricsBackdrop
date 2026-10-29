#include "view/spectrum_item.h"

#include "view/renderer_support.h"
#include "view/scene_materials.h"

#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <cmath>

namespace lw::view {
namespace {

// A quad takes two triangles, which is six vertices with nothing shared.
// Keeping them unshared is what lets every piece carry its own colour.
constexpr int kVerticesPerQuad = 6;

// How tall one block of a pixel bar is, as a share of the row's height, and
// the gap between two of them.
constexpr qreal kBlockHeight = 0.085;
constexpr qreal kBlockGap = 0.28;

// How thick the line and the dots are, as a share of the row's height.
constexpr qreal kLineThickness = 0.035;
constexpr qreal kDotHeight = 0.045;

// How thick a peak mark is, in pixels: a mark is a mark whatever the row
// is scaled to.
constexpr qreal kMarkPixels = 1.0;

// How many slices a rounded top is made of, and how much colour is left at
// the floor of a bar.
constexpr int kCapSlices = 4;
constexpr qreal kFadeAtTheFloor = 0.35;

// How much of the row a bar keeps when it has nothing to say, and how much
// of its colour. A row that drew nothing at all while nothing was playing
// would be a theme that looks broken between songs: the bars are the thing
// on screen, so they are still there, lying down.
constexpr qreal kRestingHeight = 0.045;
constexpr qreal kRestingAlpha = 0.5;

// How far under the bars their reflection reaches, as a share of how tall
// they are. The reflection is drawn inside the row rather than below it:
// below it is where the taskbar starts.
constexpr qreal kReflectionDepth = 0.4;

// How much of the row its reflection takes. None of it when there is no
// reflection, so a row without one is all bars.
[[nodiscard]] qreal reflectedShare(qreal reflection) {
    const qreal wanted = std::clamp<qreal>(reflection, 0.0, 1.0);
    return wanted * kReflectionDepth / (1.0 + wanted * kReflectionDepth);
}

struct Painted {
    uchar red = 0;
    uchar green = 0;
    uchar blue = 0;
};

[[nodiscard]] Painted mixed(const QColor& from, const QColor& to, qreal along) {
    const qreal at = std::clamp<qreal>(along, 0.0, 1.0);

    return Painted{static_cast<uchar>(
                       std::clamp<int>(qRound(from.red() * (1.0 - at) + to.red() * at), 0, 255)),
                   static_cast<uchar>(std::clamp<int>(
                       qRound(from.green() * (1.0 - at) + to.green() * at), 0, 255)),
                   static_cast<uchar>(
                       std::clamp<int>(qRound(from.blue() * (1.0 - at) + to.blue() * at), 0, 255))};
}

// One rectangle, as two triangles, in premultiplied colour: an edge at no
// opacity is an edge at no colour. The top and the bottom may be different
// strengths, which is what fades a bar out towards the floor.
void quad(QSGGeometry::ColoredPoint2D* vertices,
          int at,
          qreal left,
          qreal top,
          qreal right,
          qreal bottom,
          const Painted& colour,
          qreal alphaAtTop,
          qreal alphaAtBottom) {
    const auto place = [&](int index, qreal x, qreal y, qreal alpha) {
        const auto opacity = static_cast<uchar>(std::clamp<int>(qRound(alpha * 255), 0, 255));

        vertices[at + index].set(static_cast<float>(x),
                                 static_cast<float>(y),
                                 static_cast<uchar>(colour.red * opacity / 255),
                                 static_cast<uchar>(colour.green * opacity / 255),
                                 static_cast<uchar>(colour.blue * opacity / 255),
                                 opacity);
    };

    place(0, left, top, alphaAtTop);
    place(1, right, top, alphaAtTop);
    place(2, left, bottom, alphaAtBottom);
    place(3, right, top, alphaAtTop);
    place(4, right, bottom, alphaAtBottom);
    place(5, left, bottom, alphaAtBottom);
}

}  // namespace

qreal BarLayout::middleOf(int bar) const {
    return leftOf(bar) + barAcross / 2.0;
}

qreal BarLayout::leftOf(int bar) const {
    return bar * (barAcross + gapAcross);
}

qreal BarLayout::rightOf(int bar) const {
    return leftOf(bar) + barAcross;
}

BarLayout barLayout(qreal across, int bars, qreal gapRatio) {
    BarLayout laid;
    if (bars <= 0 || across <= 0.0) {
        return laid;
    }

    // The gap is a share of the room one bar has to itself, and the bar is
    // what is left of that room once every gap has been taken out. There
    // are one fewer gaps than bars, because the ends have none.
    const qreal gapShare = std::clamp<qreal>(gapRatio, 0.0, 0.8);
    const qreal pitch = across / bars;

    laid.gapAcross = pitch * gapShare;
    laid.barAcross =
        std::max(SpectrumItem::kThinnestBarPx, (across - laid.gapAcross * (bars - 1)) / bars);

    return laid;
}

SpectrumItem::SpectrumItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
}

QList<qreal> SpectrumItem::levels() const {
    return m_levels;
}

void SpectrumItem::setLevels(const QList<qreal>& levels) {
    m_levels = levels;
    emit levelsChanged();
    update();
}

QList<qreal> SpectrumItem::peaks() const {
    return m_peaks;
}

void SpectrumItem::setPeaks(const QList<qreal>& peaks) {
    m_peaks = peaks;
    update();
}

QString SpectrumItem::barStyle() const {
    return m_barStyle;
}

void SpectrumItem::setBarStyle(const QString& barStyle) {
    if (m_barStyle == barStyle) {
        return;
    }

    m_barStyle = barStyle;
    emit lookChanged();
    update();
}

qreal SpectrumItem::gapRatio() const {
    return m_gapRatio;
}

void SpectrumItem::setGapRatio(qreal gapRatio) {
    if (qFuzzyCompare(m_gapRatio, gapRatio)) {
        return;
    }

    m_gapRatio = gapRatio;
    emit lookChanged();
    update();
}

QColor SpectrumItem::color() const {
    return m_color;
}

void SpectrumItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }

    m_color = color;
    emit lookChanged();
    update();
}

QColor SpectrumItem::colorTo() const {
    return m_colorTo;
}

void SpectrumItem::setColorTo(const QColor& color) {
    if (m_colorTo == color) {
        return;
    }

    m_colorTo = color;
    emit lookChanged();
    update();
}

qreal SpectrumItem::reflection() const {
    return m_reflection;
}

void SpectrumItem::setReflection(qreal reflection) {
    if (qFuzzyCompare(m_reflection, reflection)) {
        return;
    }

    m_reflection = reflection;
    emit lookChanged();
    update();
}

qreal SpectrumItem::glow() const {
    return m_glow;
}

void SpectrumItem::setGlow(qreal glow) {
    if (qFuzzyCompare(m_glow, glow)) {
        return;
    }

    m_glow = glow;
    emit lookChanged();
    update();
}

bool SpectrumItem::peaksShown() const {
    return m_peaksShown;
}

void SpectrumItem::setPeaksShown(bool shown) {
    if (m_peaksShown == shown) {
        return;
    }

    m_peaksShown = shown;
    emit lookChanged();
    update();
}

namespace {

// Everything both ways of drawing a row work from, so that the two differ in
// how they draw and in nothing else.
struct Row {
    int bars = 0;
    qreal across = 0.0;
    qreal tall = 0.0;

    // The row holds the bars and their reflection, so the bars themselves
    // get what is left after the reflection has had its share.
    qreal reflectionTall = 0.0;
    qreal baseline = 0.0;
    qreal barsTall = 0.0;

    BarLayout laid;
    bool reflected = false;

    bool rounded = false;
    bool line = false;
    bool dots = false;
    bool pixel = false;

    // How many pieces a bar can be drawn in, which is what says how much
    // room the geometry needs.
    int blocks = 1;
    bool glowing = false;

    QList<qreal> levels;
    QList<qreal> peaks;

    QColor from;
    QColor to;

    qreal reflection = 0.0;
    qreal glow = 0.0;
    bool peaksShown = false;
};

// How wide a piece of this bar is drawn, which is the bar itself except in
// the two styles that are not bars.
[[nodiscard]] qreal pieceAcrossIn(const Row& row) {
    if (row.line) {
        // A line is one stroke across the row, so its pieces take the whole
        // of each bar's room and a hair more, which is what joins them.
        return row.laid.barAcross + row.laid.gapAcross + 1.0;
    }

    if (row.dots) {
        // A dot is as wide as it is tall, or as wide as its room allows.
        return std::min(row.laid.barAcross, kDotHeight * row.tall * 1.6);
    }

    return row.laid.barAcross;
}

// How tall this bar stands, whichever style it is drawn in. It is what the
// fade along a bar is measured against.
[[nodiscard]] qreal standingIn(const Row& row, qreal level) {
    return std::max(level, row.pixel ? kBlockHeight : (row.dots ? kDotHeight : kRestingHeight));
}

// Where the line through this bar's room is, for the style that joins the
// tops up.
[[nodiscard]] qreal lineHeightAt(const Row& row, int bar, qreal level) {
    const qreal next =
        bar + 1 < row.bars ? std::clamp<qreal>(row.levels.at(bar + 1), 0.0, 1.0) : level;

    return (level + next) / 2.0;
}

// --- the way a machine with no shader of ours draws it --------------------

void paintWithQuads(QSGGeometryNode* node, const Row& row) {
    const qreal barAcross = row.laid.barAcross;
    const qreal baseline = row.baseline;
    const qreal barsTall = row.barsTall;
    const qreal reflectionTall = row.reflectionTall;

    const int piecesPerBar = row.blocks + (row.peaksShown ? 1 : 0) + (row.glowing ? 1 : 0);
    const int quads = row.bars * piecesPerBar * (row.reflected ? 2 : 1);

    auto* geometry = node->geometry();
    const int wanted = quads * kVerticesPerQuad;

    if (geometry == nullptr || geometry->vertexCount() != wanted ||
        geometry->attributeCount() != 2) {
        geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), wanted);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry);
    }

    QSGGeometry::ColoredPoint2D* vertices = geometry->vertexDataAsColoredPoint2D();

    // Everything that is not drawn is drawn as nothing: the geometry is the
    // same size every frame, so a bar that has gone quiet leaves a piece
    // behind it rather than a hole in the list.
    for (int index = 0; index < wanted; ++index) {
        vertices[index].set(0, 0, 0, 0, 0, 0);
    }

    int at = 0;

    for (int bar = 0; bar < row.bars; ++bar) {
        const qreal along = row.bars > 1 ? static_cast<qreal>(bar) / (row.bars - 1) : 0.0;
        const Painted colour = mixed(row.from, row.to, along);

        const qreal level = std::clamp<qreal>(row.levels.at(bar), 0.0, 1.0);
        const qreal peak =
            bar < row.peaks.size() ? std::clamp<qreal>(row.peaks.at(bar), 0.0, 1.0) : level;

        // Measured from the left edge rather than from the middle of a slot,
        // so that nothing is left over at either end.
        const qreal middle = row.laid.middleOf(bar);

        const qreal pieceAcross = pieceAcrossIn(row);
        const qreal left = middle - pieceAcross / 2.0;
        const qreal right = middle + pieceAcross / 2.0;

        // How strong the colour is that far up the bar: full at the top of
        // it and thinner towards the floor, so a bar reads as something
        // standing in light rather than a block of paint.
        const qreal standingAt = standingIn(row, level);

        const auto strength = [&](qreal atTop) {
            const qreal up =
                standingAt > 0.0 ? std::clamp<qreal>(atTop / standingAt, 0.0, 1.0) : 1.0;

            return kFadeAtTheFloor + (1.0 - kFadeAtTheFloor) * up;
        };

        // One rectangle of a bar, between two heights and two edges, with
        // its reflection under the row if the row has one.
        const auto part = [&](qreal fromTop, qreal toTop, qreal fromX, qreal toX, qreal alpha) {
            if (at + kVerticesPerQuad > wanted) {
                return;
            }

            quad(vertices,
                 at,
                 fromX,
                 baseline - toTop * barsTall,
                 toX,
                 baseline - fromTop * barsTall,
                 colour,
                 alpha * strength(toTop),
                 alpha * strength(fromTop));
            at += kVerticesPerQuad;

            if (!row.reflected || at + kVerticesPerQuad > wanted) {
                return;
            }

            // The same piece under the row, upside down and fainter, which
            // is what a row of light standing on a dark desktop looks like.
            const qreal faded = alpha * row.reflection;

            quad(vertices,
                 at,
                 fromX,
                 baseline + fromTop * reflectionTall,
                 toX,
                 baseline + toTop * reflectionTall,
                 colour,
                 faded * (1.0 - std::min<qreal>(1.0, fromTop)),
                 faded * (1.0 - std::min<qreal>(1.0, toTop)));
            at += kVerticesPerQuad;
        };

        const auto piece = [&](qreal fromTop, qreal toTop, qreal alpha) {
            part(fromTop, toTop, left, right, alpha);
        };

        // A bar with a rounded top: the body, and then a few slices that
        // come in as a circle would. Four slices is enough to read as a
        // curve at any bar width worth rounding.
        const auto roundedBar = [&](qreal top, qreal alpha) {
            if (!row.rounded) {
                piece(0.0, top, alpha);
                return;
            }

            const qreal capTall =
                std::min(top / 2.0, barsTall > 0.0 ? (barAcross / 2.0) / barsTall : 0.0);

            piece(0.0, top - capTall, alpha);

            for (int slice = 0; slice < kCapSlices; ++slice) {
                const qreal from = top - capTall + capTall * slice / kCapSlices;
                const qreal to = top - capTall + capTall * (slice + 1) / kCapSlices;

                // As wide as the circle is halfway up this slice, which is
                // what turns a stack of rectangles into a dome.
                const qreal midway = (slice + 0.5) / kCapSlices;
                const qreal half =
                    barAcross / 2.0 * std::sqrt(std::max<qreal>(0.0, 1.0 - midway * midway));

                part(from, to, middle - half, middle + half, alpha);
            }
        };

        if (row.glowing && level > 0.0) {
            // The same bar again behind it, wider and fainter: light around
            // something is what a light looks like from here, and it is one
            // more rectangle rather than a pass over the screen.
            const qreal wider = barAcross * (0.6 + 1.4 * row.glow);

            if (at + kVerticesPerQuad <= wanted) {
                quad(vertices,
                     at,
                     middle - wider / 2.0,
                     baseline - level * barsTall - barsTall * 0.02,
                     middle + wider / 2.0,
                     baseline,
                     colour,
                     0.22 * row.glow,
                     0.22 * row.glow * kFadeAtTheFloor);
                at += kVerticesPerQuad;
            }

            if (row.reflected && at + kVerticesPerQuad <= wanted) {
                at += kVerticesPerQuad;
            }
        }

        if (row.pixel) {
            // A stack of blocks, each either lit or not: the height is cut
            // to whole blocks, which is what makes it read as a meter. The
            // lowest block stays lit with nothing playing, so the row is
            // still there between songs.
            for (int block = 0; block < row.blocks; ++block) {
                const qreal bottom = block * kBlockHeight;
                const qreal top = bottom + kBlockHeight * (1.0 - kBlockGap);

                if (top > level) {
                    if (block == 0) {
                        piece(bottom, top, kRestingAlpha);
                    }
                    break;
                }

                piece(bottom, top, 1.0);
            }
        } else if (row.dots) {
            const qreal standing = std::max(level, kDotHeight);
            piece(standing - kDotHeight, standing, level > kDotHeight ? 1.0 : kRestingAlpha);
        } else if (row.line) {
            // The tops joined up: each bar draws the piece of the line over
            // its own room, so the row is one stroke across the screen.
            const qreal middleHeight = lineHeightAt(row, bar, level);

            piece(std::max<qreal>(0.0, middleHeight - kLineThickness), middleHeight, 1.0);
        } else {
            // Lying down rather than gone: a row of bars with nothing to
            // follow is still a row of bars.
            const qreal standing = std::max(level, kRestingHeight);
            roundedBar(standing, level > kRestingHeight ? 1.0 : kRestingAlpha);
        }

        if (row.peaksShown && !row.line && !row.dots && peak > 0.0) {
            // A hair of a mark, which is all a mark has to be.
            const qreal markTall = barsTall > 0.0 ? kMarkPixels / barsTall : 0.0;
            piece(std::max<qreal>(0.0, peak - markTall), peak, 0.8);
        }
    }
}

// --- and the way a machine with one does ----------------------------------

void paintWithShader(QSGGeometryNode* node, const Row& row) {
    const qreal barAcross = row.laid.barAcross;
    const qreal baseline = row.baseline;
    const qreal barsTall = row.barsTall;

    // Each piece is one rectangle, whatever shape it ends up being drawn as:
    // there is no cap to slice up and no second rectangle standing in for
    // the light around it.
    const int piecesPerBar = (row.pixel ? row.blocks : 1) + (row.peaksShown ? 1 : 0);
    const int quads = row.bars * piecesPerBar * (row.reflected ? 2 : 1);

    auto* geometry = node->geometry();
    const int wanted = quads * kVerticesPerQuad;

    if (geometry == nullptr || geometry->vertexCount() != wanted ||
        geometry->attributeCount() != barAttributes().count) {
        geometry = new QSGGeometry(barAttributes(), wanted);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry);
    }

    auto* vertices = static_cast<BarVertex*>(geometry->vertexData());
    for (int index = 0; index < wanted; ++index) {
        vertices[index] = BarVertex{};
    }

    // How much room the light around a bar needs beside it. The shader
    // fades it out over this, so it is the one number that says how far the
    // glow reaches.
    const qreal margin =
        row.glowing ? std::max<qreal>(2.0, barAcross * (0.4 + 1.1 * row.glow)) : 0.0;

    int at = 0;

    for (int bar = 0; bar < row.bars; ++bar) {
        const qreal along = row.bars > 1 ? static_cast<qreal>(bar) / (row.bars - 1) : 0.0;
        const Painted colour = mixed(row.from, row.to, along);

        const qreal level = std::clamp<qreal>(row.levels.at(bar), 0.0, 1.0);
        const qreal peak =
            bar < row.peaks.size() ? std::clamp<qreal>(row.peaks.at(bar), 0.0, 1.0) : level;

        const qreal middle = row.laid.middleOf(bar);
        const qreal halfAcross = pieceAcrossIn(row) / 2.0;
        const qreal standing = std::max(standingIn(row, level) * barsTall, 1.0);

        // One piece, and its reflection under the row if the row has one.
        // The quad is the piece plus the room the light needs; everything
        // about its shape is left to the shader.
        const auto piece = [&](qreal fromTop, qreal toTop, qreal alpha, qreal corner) {
            const auto opacity = static_cast<uchar>(std::clamp<int>(qRound(alpha * 255), 0, 255));
            if (opacity == 0) {
                return;
            }

            // A piece standing on the floor is given a pixel below it, so
            // the row has no half-lit line along its bottom.
            const qreal bottomPx = fromTop <= 0.0 ? -1.0 : fromTop * barsTall;
            const qreal topPx = toTop * barsTall;

            const auto put =
                [&](int index, qreal x, qreal y, qreal acrossPx, qreal upPx, qreal fade) {
                    vertices[at + index].set(x,
                                             y,
                                             colour.red,
                                             colour.green,
                                             colour.blue,
                                             opacity,
                                             acrossPx,
                                             upPx,
                                             halfAcross,
                                             bottomPx,
                                             topPx,
                                             corner,
                                             fade);
                };

            if (at + kVerticesPerQuad <= wanted) {
                const qreal wide = halfAcross + margin;
                const qreal high = topPx + margin;

                const qreal leftX = middle - wide;
                const qreal rightX = middle + wide;
                const qreal topY = baseline - high;
                const qreal bottomY = baseline - bottomPx;

                put(0, leftX, topY, -wide, high, standing);
                put(1, rightX, topY, wide, high, standing);
                put(2, leftX, bottomY, -wide, bottomPx, standing);
                put(3, rightX, topY, wide, high, standing);
                put(4, rightX, bottomY, wide, bottomPx, standing);
                put(5, leftX, bottomY, -wide, bottomPx, standing);

                at += kVerticesPerQuad;
            }

            if (!row.reflected || at + kVerticesPerQuad > wanted) {
                return;
            }

            // The same piece under the row, upside down and fainter. It is
            // squashed into the room the reflection has, and it carries no
            // light of its own, which the shader reads from the sign.
            const auto faded =
                static_cast<uchar>(std::clamp<int>(qRound(alpha * row.reflection * 255), 0, 255));

            if (faded > 0) {
                const qreal squash = barsTall > 0.0 ? row.reflectionTall / barsTall : 0.0;

                const qreal leftX = middle - halfAcross;
                const qreal rightX = middle + halfAcross;
                const qreal nearY = baseline + std::max<qreal>(0.0, bottomPx) * squash;
                const qreal farY = baseline + topPx * squash;

                const auto mirror = [&](int index, qreal x, qreal y, qreal acrossPx, qreal upPx) {
                    vertices[at + index].set(x,
                                             y,
                                             colour.red,
                                             colour.green,
                                             colour.blue,
                                             faded,
                                             acrossPx,
                                             upPx,
                                             halfAcross,
                                             bottomPx,
                                             topPx,
                                             corner,
                                             -standing);
                };

                mirror(0, leftX, nearY, -halfAcross, std::max<qreal>(0.0, bottomPx));
                mirror(1, rightX, nearY, halfAcross, std::max<qreal>(0.0, bottomPx));
                mirror(2, leftX, farY, -halfAcross, topPx);
                mirror(3, rightX, nearY, halfAcross, std::max<qreal>(0.0, bottomPx));
                mirror(4, rightX, farY, halfAcross, topPx);
                mirror(5, leftX, farY, -halfAcross, topPx);
            }

            at += kVerticesPerQuad;
        };

        if (row.pixel) {
            for (int block = 0; block < row.blocks; ++block) {
                const qreal bottom = block * kBlockHeight;
                const qreal top = bottom + kBlockHeight * (1.0 - kBlockGap);

                if (top > level) {
                    if (block == 0) {
                        piece(bottom, top, kRestingAlpha, 0.0);
                    }
                    break;
                }

                piece(bottom, top, 1.0, 0.0);
            }
        } else if (row.dots) {
            // A dot is round at both ends, which is what the negative
            // corner asks the shader for.
            const qreal standingDot = std::max(level, kDotHeight);
            piece(standingDot - kDotHeight,
                  standingDot,
                  level > kDotHeight ? 1.0 : kRestingAlpha,
                  -halfAcross);
        } else if (row.line) {
            const qreal middleHeight = lineHeightAt(row, bar, level);

            piece(std::max<qreal>(0.0, middleHeight - kLineThickness), middleHeight, 1.0, 0.0);
        } else {
            const qreal standingBar = std::max(level, kRestingHeight);

            // The rounded top is a corner the shader draws as a curve
            // rather than four steps of a stack.
            piece(0.0,
                  standingBar,
                  level > kRestingHeight ? 1.0 : kRestingAlpha,
                  row.rounded ? halfAcross : 0.0);
        }

        if (row.peaksShown && !row.line && !row.dots && peak > 0.0) {
            const qreal markTall = barsTall > 0.0 ? kMarkPixels / barsTall : 0.0;
            piece(std::max<qreal>(0.0, peak - markTall), peak, 0.8, 0.0);
        }
    }
}

}  // namespace

QSGNode* SpectrumItem::updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) {
    Q_UNUSED(data)

    Row row;
    row.bars = static_cast<int>(m_levels.size());
    row.across = width();
    row.tall = height();

    if (row.bars <= 0 || row.across <= 1.0 || row.tall <= 1.0) {
        delete old;
        m_shaded = false;
        return nullptr;
    }

    // Which way this machine draws it. Both ways are the same row; one of
    // them leaves the shape of each bar to the graphics card.
    const bool shaded = rendererRunsOurShaders(this);

    auto* node = static_cast<QSGGeometryNode*>(old);

    // A change of way is a different material and a different shape of
    // vertex, so there is nothing in the old node worth keeping.
    if (node != nullptr && shaded != m_shaded) {
        delete node;
        node = nullptr;
    }

    m_shaded = shaded;

    row.reflectionTall = reflectedShare(m_reflection) * row.tall;
    row.baseline = row.tall - row.reflectionTall;
    row.barsTall = std::max<qreal>(1.0, row.baseline);

    row.laid = barLayout(row.across, row.bars, m_gapRatio);
    row.reflected = m_reflection > 0.01;

    row.rounded = m_barStyle == QLatin1String("soft");
    row.line = m_barStyle == QLatin1String("line");
    row.dots = m_barStyle == QLatin1String("dots");
    row.pixel = m_barStyle == QLatin1String("pixel");

    // A pixel bar is as many blocks as it is tall, so it is given the most
    // it could want.
    row.blocks = row.pixel ? std::max(1, static_cast<int>(1.0 / kBlockHeight) + 1)
                           : (row.rounded ? 1 + kCapSlices : 1);

    row.glowing = m_glow > 0.01;

    row.levels = m_levels;
    row.peaks = m_peaks;
    row.from = m_color;
    row.to = m_colorTo;
    row.reflection = m_reflection;
    row.glow = m_glow;
    row.peaksShown = m_peaksShown;

    if (node == nullptr) {
        node = new QSGGeometryNode;

        if (shaded) {
            auto* material = new BarMaterial;
            material->glow = static_cast<float>(m_glow);
            material->fadeAtTheFloor = static_cast<float>(kFadeAtTheFloor);
            node->setMaterial(material);
        } else {
            node->setMaterial(new QSGVertexColorMaterial);
        }

        node->setFlag(QSGNode::OwnsMaterial);
    }

    if (shaded) {
        auto* material = static_cast<BarMaterial*>(node->material());
        material->glow = static_cast<float>(m_glow);
        material->glowMargin = static_cast<float>(
            row.glowing ? std::max<qreal>(2.0, row.laid.barAcross * (0.4 + 1.1 * m_glow)) : 0.0);
        material->fadeAtTheFloor = static_cast<float>(kFadeAtTheFloor);

        paintWithShader(node, row);
        node->markDirty(QSGNode::DirtyMaterial);
    } else {
        paintWithQuads(node, row);
    }

    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}

}  // namespace lw::view
