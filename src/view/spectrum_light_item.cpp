#include "view/spectrum_light_item.h"

#include "view/spectrum_item.h"

#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <cmath>

namespace lw::view {
namespace {

// How much of the row a reflection takes, at full reflection.
constexpr qreal kMostReflected = 0.22;

// A colour and how strongly it is laid down. How much of what is under it
// it covers is a share of that strength: nothing is pure light, which adds
// and covers nothing, and a lit lamp covers some of the wallpaper so it
// still reads over a pale one.
struct Light {
    qreal r = 1.0;
    qreal g = 1.0;
    qreal b = 1.0;
    qreal strength = 0.0;
    qreal covers = 0.0;
};

[[nodiscard]] Light lightOf(const QColor& c, qreal strength, qreal covers = 0.0) {
    return {c.redF(), c.greenF(), c.blueF(), std::clamp<qreal>(strength, 0.0, 1.0),
            std::clamp<qreal>(covers, 0.0, 1.0)};
}

[[nodiscard]] QColor straightMix(const QColor& a, const QColor& b, qreal t) {
    const qreal u = std::clamp<qreal>(t, 0.0, 1.0);
    return QColor::fromRgbF(static_cast<float>(a.redF() + (b.redF() - a.redF()) * u),
                            static_cast<float>(a.greenF() + (b.greenF() - a.greenF()) * u),
                            static_cast<float>(a.blueF() + (b.blueF() - a.blueF()) * u));
}

// Between two colours, as saturated as they are: mixed straight, cyan and
// pink meet in a grey lilac, and light that colour reads as dust.
[[nodiscard]] QColor mixed(const QColor& a, const QColor& b, qreal t) {
    QColor m = straightMix(a, b, t);
    float h = 0.0F;
    float s = 0.0F;
    float v = 0.0F;
    m.getHsvF(&h, &s, &v);
    const auto want = static_cast<float>(std::max(a.hsvSaturationF(), b.hsvSaturationF()));
    const auto bright = static_cast<float>(std::max(a.valueF(), b.valueF()));
    if (h < 0.0F || s < 0.05F) {
        return m;
    }
    return QColor::fromHsvF(h, std::max(s, want), std::max(v, bright));
}

// Towards white, which is what the hottest part of a light looks like.
[[nodiscard]] QColor hot(const QColor& c, qreal t) {
    return straightMix(c, QColor(Qt::white), t);
}

class Triangles {
public:
    void vertex(qreal x, qreal y, const Light& l) {
        QSGGeometry::ColoredPoint2D p{};
        // Premultiplied: the colour at its strength, and as much coverage as
        // it is meant to have. Coverage short of the colour is what adds.
        const auto channel = [&](qreal v) {
            return static_cast<uchar>(std::lround(std::clamp<qreal>(v * l.strength, 0.0, 1.0) * 255.0));
        };
        p.set(static_cast<float>(x), static_cast<float>(y), channel(l.r), channel(l.g), channel(l.b),
              static_cast<uchar>(std::lround(l.strength * l.covers * 255.0)));
        m_points.push_back(p);
    }

    // Four corners, each its own colour: top left, top right, bottom left,
    // bottom right.
    void quad(QPointF tl, QPointF tr, QPointF bl, QPointF br, const Light& ctl, const Light& ctr,
              const Light& cbl, const Light& cbr) {
        vertex(tl.x(), tl.y(), ctl);
        vertex(tr.x(), tr.y(), ctr);
        vertex(bl.x(), bl.y(), cbl);
        vertex(tr.x(), tr.y(), ctr);
        vertex(br.x(), br.y(), cbr);
        vertex(bl.x(), bl.y(), cbl);
    }

    // A rectangle that fades from its top to its bottom.
    void column(qreal left, qreal right, qreal top, qreal bottom, const Light& up, const Light& down) {
        if (right <= left || bottom <= top) {
            return;
        }
        quad({left, top}, {right, top}, {left, bottom}, {right, bottom}, up, up, down, down);
    }

    // A rectangle that fades from one side to the other, and from top to
    // bottom: inner is the side at full strength.
    void halo(qreal inner, qreal outer, qreal top, qreal bottom, const Light& up, const Light& down) {
        if (bottom <= top) {
            return;
        }
        Light upOut = up;
        upOut.strength = 0.0;
        Light downOut = down;
        downOut.strength = 0.0;
        const qreal left = std::min(inner, outer);
        const qreal right = std::max(inner, outer);
        const bool innerLeft = inner < outer;
        quad({left, top}, {right, top}, {left, bottom}, {right, bottom}, innerLeft ? up : upOut,
             innerLeft ? upOut : up, innerLeft ? down : downOut, innerLeft ? downOut : down);
    }

    [[nodiscard]] const std::vector<QSGGeometry::ColoredPoint2D>& points() const {
        return m_points;
    }

private:
    std::vector<QSGGeometry::ColoredPoint2D> m_points;
};

struct Row {
    int bars = 0;
    qreal across = 0.0;
    qreal base = 0.0;
    qreal tall = 0.0;
    qreal reflectionTall = 0.0;
    BarLayout laid;
    QList<qreal> levels;
    QList<qreal> peaks;
    QColor from;
    QColor to;
    qreal glow = 0.0;
    qreal reflection = 0.0;
    bool peaksShown = false;

    [[nodiscard]] qreal level(int bar) const {
        return std::clamp<qreal>(levels.value(bar), 0.0, 1.0);
    }
    [[nodiscard]] QColor colourAt(int bar) const {
        return mixed(from, to, bars > 1 ? static_cast<qreal>(bar) / (bars - 1) : 0.0);
    }
};

// --- neon -------------------------------------------------------------------

void neon(Triangles& out, const Row& row) {
    const qreal core = std::max<qreal>(1.5, row.laid.barAcross * 0.55);
    const qreal reach = row.laid.barAcross * (0.35 + 1.3 * row.glow);

    for (int bar = 0; bar < row.bars; ++bar) {
        const qreal level = row.level(bar);
        const QColor c = row.colourAt(bar);

        // Quiet bars are faint as well as short, so a quiet song leaves the
        // wallpaper be.
        const qreal s = 0.25 + 0.75 * level;
        const qreal h = std::max<qreal>(1.5, level * row.tall);
        const qreal top = row.base - h;
        const qreal mid = row.laid.middleOf(bar);
        const qreal left = mid - core / 2.0;
        const qreal right = mid + core / 2.0;

        // The bar: hottest at its top, fading to the floor.
        out.column(left, right, top, row.base, lightOf(hot(c, 0.12), s, 0.55),
                   lightOf(c, s * 0.12, 0.3));

        // Its halo either side, pure light.
        if (row.glow > 0.01) {
            const qreal hs = s * (0.16 + 0.3 * row.glow);
            out.halo(left, left - reach, top, row.base, lightOf(c, hs), lightOf(c, hs * 0.15));
            out.halo(right, right + reach, top, row.base, lightOf(c, hs), lightOf(c, hs * 0.15));

            // And a little above its top, so the tip glows rather than ends.
            const qreal over = std::min(reach, h * 0.5 + 2.0);
            out.column(left, right, top - over, top, lightOf(c, 0.0), lightOf(c, hs * 1.4));
        }

        // A hot tip.
        out.column(left, right, top, top + std::min<qreal>(h, 2.0), lightOf(hot(c, 0.7), s, 0.5),
                   lightOf(hot(c, 0.7), s, 0.5));

        // Its reflection, short and quickly gone.
        if (row.reflectionTall > 0.5) {
            const qreal down = std::min(row.reflectionTall, h * 0.45);
            out.column(left, right, row.base + 1.0, row.base + 1.0 + down,
                       lightOf(c, s * 0.28 * row.reflection), lightOf(c, 0.0));
        }

        if (row.peaksShown) {
            const qreal peak = std::clamp<qreal>(row.peaks.value(bar), 0.0, 1.0);
            if (peak > level + 0.01) {
                const qreal y = row.base - peak * row.tall;
                const Light mark = lightOf(hot(c, 0.6), 0.85, 0.4);
                out.column(left - 0.5, right + 0.5, y - 1.0, y + 1.0, mark, mark);
            }
        }
    }
}

// --- led --------------------------------------------------------------------

void led(Triangles& out, const Row& row) {
    const qreal lamp = std::clamp<qreal>(row.laid.barAcross * 0.55, 3.0, 12.0);
    const qreal gap = std::max<qreal>(1.5, lamp * 0.45);
    const int rows = std::max(2, static_cast<int>(row.tall / (lamp + gap)));
    const qreal margin = lamp * 0.45 * row.glow;

    for (int bar = 0; bar < row.bars; ++bar) {
        const qreal left = row.laid.leftOf(bar);
        const qreal right = row.laid.rightOf(bar);
        // A lamp lights once its part of the bar is mostly there, so a bar
        // with next to nothing in it has none lit.
        const int lit = static_cast<int>(std::floor(row.level(bar) * rows + 0.25));
        const int peak = row.peaksShown
                             ? static_cast<int>(std::lround(
                                   std::clamp<qreal>(row.peaks.value(bar), 0.0, 1.0) * rows))
                             : 0;

        for (int r = 0; r < rows; ++r) {
            const qreal bottom = row.base - r * (lamp + gap);
            const qreal top = bottom - lamp;
            const qreal f = static_cast<qreal>(r) / (rows - 1);

            // The first colour at the floor and the second towards the top,
            // and the last lamps hot: a meter running into the red.
            QColor c = mixed(row.from, row.to, f);
            if (f > 0.8) {
                c = hot(c, (f - 0.8) * 2.5);
            }

            if (r < lit) {
                const Light on = lightOf(c, 0.95, 0.75);
                out.column(left, right, top, bottom, on, on);
                if (margin > 0.5) {
                    const Light around = lightOf(c, 0.16 * row.glow);
                    out.column(left - margin, right + margin, top - margin, bottom + margin,
                               around, around);
                }
            } else if (r == peak - 1 && peak > lit) {
                const Light mark = lightOf(hot(c, 0.6), 0.9, 0.7);
                out.column(left, right, top, bottom, mark, mark);
            } else {
                // Unlit, but there: a lamp that is off is still a lamp.
                const Light off = lightOf(c, 0.07, 0.4);
                out.column(left, right, top, bottom, off, off);
            }
        }
    }
}

// --- wave -------------------------------------------------------------------

[[nodiscard]] qreal smoothAt(const Row& row, qreal t) {
    // Catmull-Rom through the bars' levels: a line through every top that
    // bends rather than kinks.
    const int i = std::clamp(static_cast<int>(std::floor(t)), 0, row.bars - 1);
    const qreal u = t - i;
    const qreal p0 = row.level(std::max(0, i - 1));
    const qreal p1 = row.level(i);
    const qreal p2 = row.level(std::min(row.bars - 1, i + 1));
    const qreal p3 = row.level(std::min(row.bars - 1, i + 2));
    const qreal v = 0.5 * ((2.0 * p1) + (-p0 + p2) * u + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * u * u +
                           (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * u * u * u);
    return std::clamp<qreal>(v, 0.0, 1.0);
}

void wave(Triangles& out, const Row& row) {
    const int samples = std::max(2, row.bars * 4);
    const qreal thick = std::max<qreal>(2.0, row.tall * 0.012);
    const qreal reach = std::max<qreal>(4.0, row.tall * 0.07 * (0.4 + row.glow));

    qreal lastX = 0.0;
    qreal lastY = 0.0;
    qreal lastH = 0.0;
    QColor lastC;

    for (int k = 0; k < samples; ++k) {
        const qreal t = static_cast<qreal>(k) / (samples - 1) * (row.bars - 1);
        const qreal x = static_cast<qreal>(k) / (samples - 1) * row.across;
        const qreal h = std::max<qreal>(1.0, smoothAt(row, t) * row.tall);
        const qreal y = row.base - h;
        const QColor c = mixed(row.from, row.to, static_cast<qreal>(k) / (samples - 1));

        if (k > 0) {
            // Light falling from the line to the floor.
            out.quad({lastX, lastY}, {x, y}, {lastX, row.base}, {x, row.base},
                     lightOf(lastC, 0.5, 0.35), lightOf(c, 0.5, 0.35), lightOf(lastC, 0.03),
                     lightOf(c, 0.03));

            // The glow either side of the line.
            if (row.glow > 0.01) {
                const qreal g = 0.35 + 0.4 * row.glow;
                out.quad({lastX, lastY - reach}, {x, y - reach}, {lastX, lastY}, {x, y},
                         lightOf(lastC, 0.0), lightOf(c, 0.0), lightOf(lastC, g), lightOf(c, g));
            }

            // The line itself.
            const Light a = lightOf(hot(lastC, 0.55), 1.0, 0.6);
            const Light b = lightOf(hot(c, 0.55), 1.0, 0.6);
            out.quad({lastX, lastY - thick / 2.0}, {x, y - thick / 2.0}, {lastX, lastY + thick / 2.0},
                     {x, y + thick / 2.0}, a, b, a, b);

            // Its mirror under the floor, shorter and fainter.
            if (row.reflectionTall > 0.5) {
                const qreal da = std::min(row.reflectionTall, lastH * 0.4);
                const qreal db = std::min(row.reflectionTall, h * 0.4);
                const qreal s = 0.3 * row.reflection;
                out.quad({lastX, row.base + 1.0}, {x, row.base + 1.0}, {lastX, row.base + 1.0 + da},
                         {x, row.base + 1.0 + db}, lightOf(lastC, s), lightOf(c, s),
                         lightOf(lastC, 0.0), lightOf(c, 0.0));
            }
        }

        lastX = x;
        lastY = y;
        lastH = h;
        lastC = c;
    }
}

// --- curtain ----------------------------------------------------------------

void curtain(Triangles& out, const Row& row) {
    const qreal pitch = row.bars > 0 ? row.across / row.bars : row.across;
    const qreal half = pitch * (0.5 + 0.4 * row.glow);

    for (int bar = 0; bar < row.bars; ++bar) {
        const qreal level = row.level(bar);
        // Steeply: the curtain is dark where the song is quiet and bright
        // only where it is loud, which is what makes it read at all.
        const qreal a = std::pow(level, 2.0);
        if (a < 0.004) {
            continue;
        }

        const QColor c = row.colourAt(bar);
        const qreal mid = row.laid.middleOf(bar);
        const qreal span = row.tall * (0.35 + 0.65 * level);
        const qreal top = row.base - span;
        const qreal full = top + span * 0.35;

        // Hanging from nothing, brightest a third of the way down, and
        // thinning towards the floor; soft at both sides.
        for (const qreal side : {-1.0, 1.0}) {
            out.halo(mid, mid + side * half, top, full, lightOf(c, 0.0), lightOf(c, a * 0.85));
            out.halo(mid, mid + side * half, full, row.base, lightOf(c, a * 0.85),
                     lightOf(c, a * 0.15));
        }

        // A bright thread down its middle.
        out.column(mid - 0.75, mid + 0.75, top + span * 0.12, row.base, lightOf(hot(c, 0.4), a * 0.5),
                   lightOf(c, a * 0.12));
    }
}

}  // namespace

SpectrumLightItem::SpectrumLightItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
}

QList<qreal> SpectrumLightItem::levels() const { return m_levels; }
void SpectrumLightItem::setLevels(const QList<qreal>& levels) {
    m_levels = levels;
    emit levelsChanged();
    update();
}
QList<qreal> SpectrumLightItem::peaks() const { return m_peaks; }
void SpectrumLightItem::setPeaks(const QList<qreal>& peaks) {
    m_peaks = peaks;
    emit levelsChanged();
    update();
}

#define LW_LOOK_SETTER(Type, name, setter, member)                                                \
    Type SpectrumLightItem::name() const { return member; }                                       \
    void SpectrumLightItem::setter(Type value) {                                                  \
        if (member == value) {                                                                    \
            return;                                                                               \
        }                                                                                         \
        member = value;                                                                           \
        emit lookChanged();                                                                       \
        update();                                                                                 \
    }

QString SpectrumLightItem::look() const { return m_look; }
void SpectrumLightItem::setLook(const QString& look) {
    if (m_look == look) {
        return;
    }
    m_look = look;
    emit lookChanged();
    update();
}
QColor SpectrumLightItem::color() const { return m_color; }
void SpectrumLightItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit lookChanged();
    update();
}
QColor SpectrumLightItem::colorTo() const { return m_colorTo; }
void SpectrumLightItem::setColorTo(const QColor& color) {
    if (m_colorTo == color) {
        return;
    }
    m_colorTo = color;
    emit lookChanged();
    update();
}
LW_LOOK_SETTER(qreal, gapRatio, setGapRatio, m_gapRatio)
LW_LOOK_SETTER(qreal, reflection, setReflection, m_reflection)
LW_LOOK_SETTER(qreal, glow, setGlow, m_glow)
LW_LOOK_SETTER(bool, peaksShown, setPeaksShown, m_peaksShown)

#undef LW_LOOK_SETTER

QSGNode* SpectrumLightItem::updatePaintNode(QSGNode* old, UpdatePaintNodeData* /*data*/) {
    auto* node = static_cast<QSGGeometryNode*>(old);

    Row row;
    row.bars = static_cast<int>(m_levels.size());
    row.across = width();
    if (row.bars <= 0 || row.across <= 1.0 || height() <= 1.0) {
        delete node;
        return nullptr;
    }

    row.reflection = std::clamp<qreal>(m_reflection, 0.0, 1.0);
    row.reflectionTall = row.reflection > 0.01 ? height() * kMostReflected : 0.0;
    row.base = height() - row.reflectionTall;
    row.tall = std::max<qreal>(1.0, row.base);
    row.laid = barLayout(row.across, row.bars, m_gapRatio);
    row.levels = m_levels;
    row.peaks = m_peaks;
    row.from = m_color;
    row.to = m_colorTo;
    row.glow = std::clamp<qreal>(m_glow, 0.0, 1.0);
    row.peaksShown = m_peaksShown;

    Triangles out;
    if (m_look == QLatin1String("led")) {
        led(out, row);
    } else if (m_look == QLatin1String("wave")) {
        wave(out, row);
    } else if (m_look == QLatin1String("curtain")) {
        curtain(out, row);
    } else {
        neon(out, row);
    }

    const auto& points = out.points();
    if (points.empty()) {
        delete node;
        return nullptr;
    }

    if (node == nullptr) {
        node = new QSGGeometryNode;
        auto* geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setFlag(QSGNode::OwnsMaterial);
    }

    QSGGeometry* geometry = node->geometry();
    const int count = static_cast<int>(points.size());
    if (geometry->vertexCount() != count) {
        geometry->allocate(count);
    }
    std::copy(points.begin(), points.end(), geometry->vertexDataAsColoredPoint2D());

    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}

}  // namespace lw::view
