#include "view/spectrum_item.h"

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

QSGNode* SpectrumItem::updatePaintNode(QSGNode* old, UpdatePaintNodeData* data) {
    Q_UNUSED(data)

    const int bars = static_cast<int>(m_levels.size());
    const qreal across = width();
    const qreal tall = height();

    if (bars <= 0 || across <= 1.0 || tall <= 1.0) {
        delete old;
        return nullptr;
    }

    auto* node = static_cast<QSGGeometryNode*>(old);
    if (node == nullptr) {
        node = new QSGGeometryNode;

        auto* material = new QSGVertexColorMaterial;
        node->setMaterial(material);
        node->setFlag(QSGNode::OwnsMaterial);
    }

    // The row holds the bars and their reflection, so the bars themselves
    // get what is left after the reflection has its share.
    const qreal reflectionTall = reflectedShare(m_reflection) * tall;
    const qreal baseline = tall - reflectionTall;
    const qreal barsTall = std::max<qreal>(1.0, baseline);

    // The row fills the width it was given, with the first bar against one
    // margin and the last against the other.
    const BarLayout laid = barLayout(across, bars, m_gapRatio);
    const qreal barAcross = laid.barAcross;
    const qreal gapAcross = laid.gapAcross;

    const bool reflected = m_reflection > 0.01;

    // How many pieces each bar is drawn in, which is what says how much
    // room the geometry needs. A pixel bar is as many blocks as it is tall,
    // so it is given the most it could want.
    const int blocks = m_barStyle == QLatin1String("pixel")
                           ? std::max(1, static_cast<int>(1.0 / kBlockHeight) + 1)
                           : (m_barStyle == QLatin1String("soft") ? 1 + kCapSlices : 1);

    const bool glowing = m_glow > 0.01;
    const int piecesPerBar = blocks + (m_peaksShown ? 1 : 0) + (glowing ? 1 : 0);
    const int quads = bars * piecesPerBar * (reflected ? 2 : 1);

    auto* geometry = node->geometry();
    const int wanted = quads * kVerticesPerQuad;

    if (geometry == nullptr || geometry->vertexCount() != wanted) {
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

    const bool rounded = m_barStyle == QLatin1String("soft");
    const bool line = m_barStyle == QLatin1String("line");
    const bool dots = m_barStyle == QLatin1String("dots");
    const bool pixel = m_barStyle == QLatin1String("pixel");

    int at = 0;

    for (int bar = 0; bar < bars; ++bar) {
        const qreal along = bars > 1 ? static_cast<qreal>(bar) / (bars - 1) : 0.0;
        const Painted colour = mixed(m_color, m_colorTo, along);

        const qreal level = std::clamp<qreal>(m_levels.at(bar), 0.0, 1.0);
        const qreal peak =
            bar < m_peaks.size() ? std::clamp<qreal>(m_peaks.at(bar), 0.0, 1.0) : level;

        // Measured from the left edge rather than from the middle of a
        // slot, so that nothing is left over at either end.
        const qreal middle = laid.middleOf(bar);

        // A line is one stroke across the row, so its pieces take the whole
        // of each bar's room and a hair more, which is what joins them. A
        // dot is as wide as it is tall, or as wide as its room allows.
        const qreal dotAcross = std::min(barAcross, kDotHeight * tall * 1.6);
        const qreal pieceAcross =
            line ? barAcross + gapAcross + 1.0 : (dots ? dotAcross : barAcross);

        const qreal left = middle - pieceAcross / 2.0;
        const qreal right = middle + pieceAcross / 2.0;

        // How strong the colour is that far up the bar: full at the top of
        // it and thinner towards the floor, so a bar reads as something
        // standing in light rather than a block of paint. The bar's own
        // height is what the fade is measured against, which is why it is
        // written down before the bar is drawn.
        qreal standingAt = 1.0;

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

            if (!reflected || at + kVerticesPerQuad > wanted) {
                return;
            }

            // The same piece under the row, upside down and fainter, which
            // is what a row of light standing on a dark desktop looks like.
            const qreal faded = alpha * m_reflection;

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
            if (!rounded) {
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

        if (glowing && level > 0.0) {
            // The same bar again behind it, wider and fainter: light around
            // something is what a light looks like from here, and it is one
            // more rectangle rather than a pass over the screen.
            const qreal wider = barAcross * (0.6 + 1.4 * m_glow);

            if (at + kVerticesPerQuad <= wanted) {
                quad(vertices,
                     at,
                     middle - wider / 2.0,
                     baseline - level * barsTall - barsTall * 0.02,
                     middle + wider / 2.0,
                     baseline,
                     colour,
                     0.22 * m_glow,
                     0.22 * m_glow * kFadeAtTheFloor);
                at += kVerticesPerQuad;
            }

            if (reflected && at + kVerticesPerQuad <= wanted) {
                at += kVerticesPerQuad;
            }
        }

        // What the fade is measured against: how tall this bar is standing,
        // whichever style it is drawn in.
        standingAt = std::max(level, pixel ? kBlockHeight : (dots ? kDotHeight : kRestingHeight));

        if (pixel) {
            // A stack of blocks, each either lit or not: the height is cut
            // to whole blocks, which is what makes it read as a meter. The
            // lowest block stays lit with nothing playing, so the row is
            // still there between songs.
            for (int block = 0; block < blocks; ++block) {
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
        } else if (dots) {
            const qreal standing = std::max(level, kDotHeight);
            piece(standing - kDotHeight, standing, level > kDotHeight ? 1.0 : kRestingAlpha);
        } else if (line) {
            // The tops joined up: each bar draws the piece of the line over
            // its own room, so the row is one stroke across the screen.
            const qreal next =
                bar + 1 < bars ? std::clamp<qreal>(m_levels.at(bar + 1), 0.0, 1.0) : level;
            const qreal middleHeight = (level + next) / 2.0;

            piece(std::max<qreal>(0.0, middleHeight - kLineThickness), middleHeight, 1.0);
        } else {
            // Lying down rather than gone: a row of bars with nothing to
            // follow is still a row of bars.
            const qreal standing = std::max(level, kRestingHeight);
            roundedBar(standing, level > kRestingHeight ? 1.0 : kRestingAlpha);
        }

        if (m_peaksShown && !line && !dots && peak > 0.0) {
            // A hair of a mark, which is all a mark has to be.
            const qreal markTall = barsTall > 0.0 ? kMarkPixels / barsTall : 0.0;
            piece(std::max<qreal>(0.0, peak - markTall), peak, 0.8);
        }
    }

    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}

}  // namespace lw::view
