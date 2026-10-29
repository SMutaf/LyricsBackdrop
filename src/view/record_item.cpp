#include "view/record_item.h"

#include <QBrush>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>
#include <QRectF>
#include <QSizeF>

#include <algorithm>

namespace lw::view {
namespace {

// How far apart the grooves are, as a share of the record's width. Fine
// enough to read as grooves rather than as rings, and never so fine that
// they turn into a flat grey.
constexpr qreal kGrooveSpacing = 0.004;

// Where the grooves run: in from the rim, out to the label.
constexpr qreal kOutermostGroove = 0.985;
constexpr qreal kInnermostGroove = RecordItem::kLabelShare + 0.03;

constexpr int kMostGrooves = 400;

// How long one picture takes to become the next. Long enough to be a change
// of record rather than a change of picture.
constexpr int kChangeMs = 420;

[[nodiscard]] QColor lifted(const QColor& base, int by) {
    return QColor::fromHsl(base.hslHue() < 0 ? 0 : base.hslHue(),
                           base.hslSaturation(),
                           std::clamp(base.lightness() + by, 0, 255),
                           base.alpha());
}

}  // namespace

RecordItem::RecordItem(QQuickItem* parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);

    // The only thing that is painted again after the first time, and only
    // while one picture is becoming the next.
    m_change.setDuration(kChangeMs);
    m_change.setStartValue(0.0);
    m_change.setEndValue(1.0);

    connect(&m_change, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_turned = value.toReal();
        update();
    });

    connect(&m_change, &QVariantAnimation::finished, this, [this] {
        m_turned = 1.0;
        m_previous = QImage{};
        update();
    });

    // Painted once into a texture and turned by the graphics card from then
    // on. The default target is an image the scene graph uploads, which is
    // what this wants: a framebuffer of its own would be a second surface
    // per record, and on a machine drawing offscreen it is not always there
    // to be had.
}

QColor RecordItem::discColor() const {
    return m_discColor;
}

void RecordItem::setDiscColor(const QColor& color) {
    if (m_discColor == color) {
        return;
    }

    m_discColor = color;
    emit lookChanged();
    update();
}

QColor RecordItem::labelColor() const {
    return m_labelColor;
}

void RecordItem::setLabelColor(const QColor& color) {
    if (m_labelColor == color) {
        return;
    }

    m_labelColor = color;
    emit lookChanged();
    update();
}

QUrl RecordItem::artwork() const {
    return m_artwork;
}

void RecordItem::setArtwork(const QUrl& artwork) {
    if (m_artwork == artwork) {
        return;
    }

    m_artwork = artwork;
    emit artworkChanged();

    QImage arriving;
    if (!m_artwork.isEmpty()) {
        arriving.load(m_artwork.isLocalFile() ? m_artwork.toLocalFile() : m_artwork.toString());
    }

    m_previous = m_picture;
    m_picture = arriving;

    if (m_previous.isNull() && m_picture.isNull()) {
        m_turned = 1.0;
        update();
        return;
    }

    m_change.stop();
    m_change.start();
}

// A picture on the label: cut to the circle and filled by it, so that a
// square cover is a round label rather than a square one.
void RecordItem::paintLabel(QPainter* painter,
                            const QImage& picture,
                            const QPointF& middle,
                            qreal radius,
                            qreal howMuch) const {
    if (picture.isNull() || howMuch <= 0.0) {
        return;
    }

    const QRectF label(middle.x() - radius, middle.y() - radius, radius * 2, radius * 2);

    QPainterPath round;
    round.addEllipse(label);

    painter->save();
    painter->setOpacity(std::clamp<qreal>(howMuch, 0.0, 1.0));
    painter->setClipPath(round);

    // Filled rather than fitted: the middle of a cover is what belongs on
    // a label, and the corners of it are not missed.
    const QSizeF covering =
        QSizeF(picture.size()).scaled(label.size(), Qt::KeepAspectRatioByExpanding);

    const QRectF into(label.center().x() - covering.width() / 2.0,
                      label.center().y() - covering.height() / 2.0,
                      covering.width(),
                      covering.height());

    painter->drawImage(into, picture);
    painter->restore();
}

void RecordItem::paint(QPainter* painter) {
    const qreal side = std::min(width(), height());
    if (side <= 1.0) {
        return;
    }

    painter->setRenderHint(QPainter::Antialiasing, true);

    const QPointF middle(width() / 2.0, height() / 2.0);
    const qreal radius = side / 2.0;

    // The vinyl, a little lighter towards the rim: a flat circle reads as a
    // hole in the wallpaper rather than as something lying on it.
    QRadialGradient vinyl(middle, radius);
    vinyl.setColorAt(0.0, lifted(m_discColor, 6));
    vinyl.setColorAt(0.72, m_discColor);
    vinyl.setColorAt(1.0, lifted(m_discColor, 10));

    painter->setPen(Qt::NoPen);
    painter->setBrush(vinyl);
    painter->drawEllipse(middle, radius, radius);

    // The grooves. Each one is a ring a hair lighter than the vinyl, and
    // every few of them a little lighter still, which is what gives a record
    // its banding without anything being drawn for it.
    const int grooves = std::min(
        kMostGrooves, static_cast<int>((kOutermostGroove - kInnermostGroove) / kGrooveSpacing));

    const qreal thickness = std::max<qreal>(0.5, radius * kGrooveSpacing * 0.45);

    for (int index = 0; index < grooves; ++index) {
        const qreal along = static_cast<qreal>(index) / std::max(1, grooves - 1);
        const qreal at =
            radius * (kOutermostGroove - along * (kOutermostGroove - kInnermostGroove));

        const bool banded = index % 9 == 0;
        QColor groove = lifted(m_discColor, banded ? 26 : 14);
        groove.setAlphaF(banded ? 0.55 : 0.38);

        painter->setPen(QPen(groove, thickness));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(middle, at, at);
    }

    // The paper label, and the hole in the middle of it.
    const qreal labelRadius = radius * kLabelShare;

    QRadialGradient paper(middle, labelRadius);
    paper.setColorAt(0.0, lifted(m_labelColor, 8));
    paper.setColorAt(1.0, m_labelColor);

    painter->setPen(Qt::NoPen);
    painter->setBrush(paper);
    painter->drawEllipse(middle, labelRadius, labelRadius);

    // A ring around the paper, where it is stuck down.
    QColor edge = lifted(m_labelColor, -30);
    edge.setAlphaF(0.5);
    painter->setPen(QPen(edge, std::max<qreal>(1.0, radius * 0.004)));
    painter->setBrush(Qt::NoBrush);
    painter->drawEllipse(middle, labelRadius, labelRadius);

    // Whatever is on the label, over the paper and under the hole.
    paintLabel(painter, m_previous, middle, labelRadius, 1.0 - m_turned);
    paintLabel(painter, m_picture, middle, labelRadius, m_turned);

    const qreal spindle = radius * kSpindleShare;
    painter->setPen(Qt::NoPen);
    painter->setBrush(lifted(m_discColor, -8));
    painter->drawEllipse(middle, spindle, spindle);
}

}  // namespace lw::view
