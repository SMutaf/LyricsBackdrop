#include "view/word_dust_item.h"

#include <QFont>
#include <QFontMetricsF>
#include <QImage>
#include <QPainter>
#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>
#include <QVariantMap>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::view {
namespace {

constexpr int kCornersEach = 6;

// The first try at how far apart a line's spots are, and how much further
// each time there turn out to be too many.
constexpr float kFirstStep = 3.4F;
constexpr float kStepMore = 0.2F;

// How long a mote takes to its letter and back adrift, in seconds.
constexpr float kComesIn = 0.5F;
constexpr float kGoesIn = 0.6F;

// A number from nothing to one, always the same for the same `i`.
[[nodiscard]] float chance(int i) {
    const double s = std::sin(i * 127.1 + 311.7) * 43758.5453;
    return static_cast<float>(s - std::floor(s));
}

[[nodiscard]] float clamped(float x) {
    return std::clamp(x, 0.0F, 1.0F);
}

[[nodiscard]] float between(float from, float to, float share) {
    return from + (to - from) * share;
}

// Slow at both ends.
[[nodiscard]] float eased(float x) {
    const float at = clamped(x);
    return at < 0.5F ? 4 * at * at * at : 1 - std::pow(-2 * at + 2, 3.0F) / 2;
}

// What never changes about a mote: where it drifts about, as shares of the
// item, and two chances of its own.
struct Home {
    float x = 0;
    float y = 0;
    float first = 0;
    float second = 0;
};

[[nodiscard]] const std::vector<Home>& homes() {
    static const std::vector<Home> all = [] {
        std::vector<Home> made;
        made.reserve(WordDustItem::kMotes);
        for (int i = 0; i < WordDustItem::kMotes; ++i) {
            made.push_back({chance(i), chance(i + 5000), chance(i + 9000), chance(i + 13000)});
        }
        return made;
    }();
    return all;
}

[[nodiscard]] uchar asByte(float share) {
    return static_cast<uchar>(std::lround(clamped(share) * 255.0F));
}

}  // namespace

WordDustItem::WordDustItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents);
}

qreal WordDustItem::now() const {
    return m_now;
}

void WordDustItem::setNow(qreal now) {
    if (qFuzzyCompare(m_now, now)) {
        return;
    }
    m_now = now;
    emit nowChanged();
    update();
}

qreal WordDustItem::pace() const {
    return m_pace;
}

void WordDustItem::setPace(qreal pace) {
    m_pace = qMax(0.001, pace);
    emit lookChanged();
    update();
}

QVariantList WordDustItem::lines() const {
    return m_told;
}

void WordDustItem::setLines(const QVariantList& lines) {
    if (m_told == lines) {
        return;
    }
    m_told = lines;
    gather();
    emit linesChanged();
    update();
}

QString WordDustItem::family() const {
    return m_family;
}

void WordDustItem::setFamily(const QString& family) {
    if (m_family == family) {
        return;
    }
    m_family = family;
    m_lines.clear();
    gather();
    emit linesChanged();
    update();
}

int WordDustItem::weight() const {
    return m_weight;
}

void WordDustItem::setWeight(int weight) {
    if (m_weight == weight) {
        return;
    }
    m_weight = weight;
    m_lines.clear();
    gather();
    emit linesChanged();
    update();
}

QColor WordDustItem::color() const {
    return m_color;
}

void WordDustItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit lookChanged();
    update();
}

QUrl WordDustItem::cover() const {
    return m_cover;
}

void WordDustItem::setCover(const QUrl& cover) {
    if (m_cover == cover) {
        return;
    }
    m_cover = cover;
    readCover();
    emit coverChanged();
    update();
}

qreal WordDustItem::coverShown() const {
    return m_coverShown;
}

void WordDustItem::setCoverShown(qreal shown) {
    if (qFuzzyCompare(1 + m_coverShown, 1 + shown)) {
        return;
    }
    m_coverShown = shown;
    emit lookChanged();
    update();
}

qreal WordDustItem::coverSide() const {
    return m_coverSide;
}

void WordDustItem::setCoverSide(qreal side) {
    m_coverSide = side;
    emit lookChanged();
    update();
}

int WordDustItem::motesIn(int line) const {
    for (const Line& one : m_lines) {
        if (one.number == line) {
            return static_cast<int>(one.spots.size());
        }
    }
    return 0;
}

// The lines asked for, those there already kept as they are: finding a
// line's spots draws it, which is not to be done again with every one that
// begins.
void WordDustItem::gather() {
    QList<Line> lines;
    lines.reserve(m_told.size());
    for (const QVariant& one : std::as_const(m_told)) {
        const QVariantMap told = one.toMap();
        const auto kept = std::find_if(m_lines.cbegin(), m_lines.cend(), [&told](const Line& line) {
            return line.told == told;
        });
        lines.append(kept != m_lines.cend() ? *kept : spotted(told));
    }
    m_lines = lines;
}

// Draws each word by itself and puts a spot wherever there is ink on an even
// grid, wider apart for a line with more ink in it than there are motes.
WordDustItem::Line WordDustItem::spotted(const QVariantMap& told) const {
    Line line;
    line.told = told;
    line.number = told.value(QStringLiteral("line")).toInt();
    line.out = told.value(QStringLiteral("out")).toDouble();

    struct Inked {
        QImage ink;
        QPointF corner;
        float comes = 0;
    };
    QList<Inked> words;
    for (const QVariant& one : told.value(QStringLiteral("words")).toList()) {
        const QVariantMap word = one.toMap();
        const double size = word.value(QStringLiteral("size")).toDouble();
        const QString text = word.value(QStringLiteral("t")).toString();
        if (size < 4 || text.isEmpty()) {
            continue;
        }

        QFont font(m_family);
        font.setPixelSize(qMax(1, qRound(size)));
        font.setWeight(static_cast<QFont::Weight>(std::clamp(m_weight, 1, 1000)));
        const double wide = QFontMetricsF(font).horizontalAdvance(text);

        Inked inked;
        inked.ink = QImage(qCeil(wide + size * 0.2), qCeil(size * 1.7), QImage::Format_Grayscale8);
        inked.ink.fill(Qt::black);
        QPainter painter(&inked.ink);
        painter.setRenderHint(QPainter::TextAntialiasing);
        painter.setFont(font);
        painter.setPen(Qt::white);
        painter.drawText(QPointF(size * 0.1, size * 1.2), text);
        painter.end();

        // The foot of the letters stands where the text under the motes has
        // it.
        inked.corner = QPointF(word.value(QStringLiteral("x")).toDouble() - wide / 2 - size * 0.1,
                               word.value(QStringLiteral("y")).toDouble() + size * 0.35 - size * 1.2);
        inked.comes = word.value(QStringLiteral("comes")).toFloat();
        words.append(inked);
    }

    for (line.step = kFirstStep; line.step < 60.0F; line.step += kStepMore) {
        line.spots.clear();
        for (const Inked& word : std::as_const(words)) {
            for (float y = line.step / 2; y < static_cast<float>(word.ink.height()); y += line.step) {
                const uchar* row = word.ink.constScanLine(static_cast<int>(y));
                for (float x = line.step / 2; x < static_cast<float>(word.ink.width()); x += line.step) {
                    if (row[static_cast<int>(x)] > 120) {
                        line.spots.append({static_cast<float>(word.corner.x()) + x,
                                           static_cast<float>(word.corner.y()) + y, word.comes});
                    }
                }
            }
        }
        if (line.spots.size() <= kMostInALine) {
            break;
        }
    }
    return line;
}

void WordDustItem::readCover() {
    m_coverDots.clear();

    const QString file = m_cover.isLocalFile() ? m_cover.toLocalFile()
                         : m_cover.scheme() == QStringLiteral("qrc") ? QLatin1Char(':') + m_cover.path()
                                                                     : QString{};
    const QImage read = file.isEmpty() ? QImage{} : QImage(file);
    if (read.isNull()) {
        return;
    }
    const QImage small = read.scaled(kCoverDots, kCoverDots, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation)
                             .convertToFormat(QImage::Format_RGB32);
    const int left = (small.width() - kCoverDots) / 2;
    const int top = (small.height() - kCoverDots) / 2;

    m_coverDots.reserve(static_cast<size_t>(kCoverDots) * kCoverDots);
    for (int y = 0; y < kCoverDots; ++y) {
        const auto* row = reinterpret_cast<const QRgb*>(small.constScanLine(top + y));
        for (int x = 0; x < kCoverDots; ++x) {
            const QRgb dot = row[left + x];
            const float red = static_cast<float>(qRed(dot)) / 255.0F;
            const float green = static_cast<float>(qGreen(dot)) / 255.0F;
            const float blue = static_cast<float>(qBlue(dot)) / 255.0F;
            // A little lighter than it is, for being seen in dots.
            m_coverDots.push_back({qMin(1.0F, red + 0.12F), qMin(1.0F, green + 0.12F), qMin(1.0F, blue + 0.12F),
                                   red * 0.3F + green * 0.59F + blue * 0.11F});
        }
    }
}

void WordDustItem::workOut() {
    const std::vector<Home>& all = homes();
    m_motes.resize(kMotes);

    const auto wide = static_cast<float>(width());
    const auto tall = static_cast<float>(height());
    const auto pace = static_cast<float>(m_pace);
    const float red = static_cast<float>(m_color.redF());
    const float green = static_cast<float>(m_color.greenF());
    const float blue = static_cast<float>(m_color.blueF());

    // Adrift: each about a place of its own, all of them slowly to one side.
    // The remainder is taken before the rounding to a smaller number, so that
    // an hour into a song they drift as smoothly as at its start.
    static thread_local std::vector<QPointF> adrift;
    static thread_local std::vector<float> settled;
    adrift.resize(kMotes);
    settled.assign(kMotes, 0.0F);
    for (int i = 0; i < kMotes; ++i) {
        const Home& home = all[static_cast<size_t>(i)];
        double x = home.x * width() + std::sin(m_now * 0.23 + i) * 16 + m_now * (4 + 7 * home.first);
        x = width() > 0 ? x - std::floor(x / width()) * width() : 0;
        const double y = home.y * height() + std::cos(m_now * 0.19 + i * 1.7) * 13;
        adrift[static_cast<size_t>(i)] = QPointF(x, y);

        // Fainter towards the edges, where they come and go.
        const float edge = clamped(static_cast<float>(std::min({x, width() - x, y, height() - y})) / 50.0F);
        Mote& mote = m_motes[static_cast<size_t>(i)];
        mote = {static_cast<float>(x), static_cast<float>(y), 1.5F, red, green, blue,
                (0.16F + 0.3F * home.first) * edge};
    }

    // Gathered: each line's spots are shared out among the motes from a
    // different one on, so that the same few are not always the ones at rest.
    for (const Line& line : std::as_const(m_lines)) {
        const auto since = static_cast<float>(m_now - line.out) / pace;
        if (since > kGoesIn + 0.2F) {
            continue;
        }
        const int from = line.number * 1130;
        for (qsizetype k = 0; k < line.spots.size(); ++k) {
            const Spot& spot = line.spots.at(k);
            const int i = static_cast<int>((from + k * 7) % kMotes);
            const Home& home = all[static_cast<size_t>(i)];

            const float come = eased((static_cast<float>(m_now - static_cast<double>(spot.comes)) / pace + 0.05F -
                                      home.first * 0.13F) / kComesIn);
            if (come <= 0) {
                continue;
            }
            const float there = come * (1 - eased((since - home.second * 0.18F) / kGoesIn));
            if (there <= 0) {
                continue;
            }

            // Not straight there, but round to one side.
            const float aside = std::sin(std::numbers::pi_v<float> * there) * 46 * (home.second - 0.5F);
            Mote& mote = m_motes[static_cast<size_t>(i)];
            const QPointF& out = adrift[static_cast<size_t>(i)];
            mote.x += (wide / 2 + spot.x - static_cast<float>(out.x())) * there + aside;
            mote.y += (tall / 2 + spot.y - static_cast<float>(out.y())) * there - aside * 0.8F;
            if (there > settled[static_cast<size_t>(i)]) {
                settled[static_cast<size_t>(i)] = there;
                mote.alpha = between(0.16F + 0.3F * home.first, 1, there);
                mote.side = between(1.5F, line.step * 0.84F, there);
            }
        }
    }

    // And the cover, over whatever else they were doing.
    const auto shown = static_cast<float>(m_coverShown);
    if (shown > 0 && !m_coverDots.empty()) {
        const float side = static_cast<float>(m_coverSide);
        const float apart = side / kCoverDots;
        for (size_t i = 0; i < m_coverDots.size() && i < m_motes.size(); ++i) {
            const CoverDot& dot = m_coverDots[i];
            const float there = clamped(shown * 1.35F - all[i].first * 0.35F);
            const auto column = static_cast<float>(i % kCoverDots);
            const auto row = static_cast<float>(i / kCoverDots);
            Mote& mote = m_motes[i];
            mote.x = between(mote.x, wide / 2 - side / 2 + (column + 0.5F) * apart, there);
            mote.y = between(mote.y, tall / 2 - side / 2 + (row + 0.5F) * apart, there);
            mote.side = between(mote.side, apart * (0.3F + 0.65F * dot.light), there);
            mote.alpha = between(mote.alpha, 1, there);
            const float tinted = clamped(there * 2.5F);
            mote.red = between(mote.red, dot.red, tinted);
            mote.green = between(mote.green, dot.green, tinted);
            mote.blue = between(mote.blue, dot.blue, tinted);
        }
    }
}

QSGNode* WordDustItem::updatePaintNode(QSGNode* node, UpdatePaintNodeData* /*data*/) {
    auto* drawn = static_cast<QSGGeometryNode*>(node);
    if (width() <= 0 || height() <= 0) {
        delete drawn;
        return nullptr;
    }

    if (drawn == nullptr) {
        drawn = new QSGGeometryNode;
        auto* geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), kMotes * kCornersEach);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        geometry->setVertexDataPattern(QSGGeometry::StreamPattern);
        drawn->setGeometry(geometry);
        drawn->setFlag(QSGNode::OwnsGeometry);
        auto* material = new QSGVertexColorMaterial;
        material->setFlag(QSGMaterial::Blending);
        drawn->setMaterial(material);
        drawn->setFlag(QSGNode::OwnsMaterial);
    }

    workOut();

    QSGGeometry::ColoredPoint2D* corner = drawn->geometry()->vertexDataAsColoredPoint2D();
    for (const Mote& mote : m_motes) {
        const float half = mote.side / 2;
        const float alpha = clamped(mote.alpha);
        const uchar red = asByte(mote.red * alpha);
        const uchar green = asByte(mote.green * alpha);
        const uchar blue = asByte(mote.blue * alpha);
        const uchar through = asByte(alpha);
        const float left = mote.x - half;
        const float right = mote.x + half;
        const float top = mote.y - half;
        const float foot = mote.y + half;
        (corner++)->set(left, top, red, green, blue, through);
        (corner++)->set(right, top, red, green, blue, through);
        (corner++)->set(left, foot, red, green, blue, through);
        (corner++)->set(right, top, red, green, blue, through);
        (corner++)->set(right, foot, red, green, blue, through);
        (corner++)->set(left, foot, red, green, blue, through);
    }
    drawn->markDirty(QSGNode::DirtyGeometry);
    return drawn;
}

}  // namespace lw::view
