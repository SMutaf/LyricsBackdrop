#include "view/artwork_backdrop.h"

#include <QColor>
#include <QImage>
#include <QImageReader>
#include <QPainter>
#include <QRectF>

#include <algorithm>

namespace lw::view {

ArtworkBackdrop::ArtworkBackdrop(QQuickItem* parent) : QQuickPaintedItem(parent) {
    // The picture is a dozen pixels across and drawn over the whole item,
    // so the painter is asked to make the most of them.
    setSmooth(true);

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
}

QUrl ArtworkBackdrop::artwork() const {
    return m_artwork;
}

QImage ArtworkBackdrop::blurred(const QUrl& artwork) {
    if (artwork.isEmpty()) {
        return {};
    }

    // Read small: a cover may be of many megapixels, and this wants a few of
    // its colours.
    QImageReader reader(artwork.isLocalFile() ? artwork.toLocalFile() : artwork.toString());
    if (reader.size().width() > 256) {
        reader.setScaledSize(reader.size().scaled(256, 256, Qt::KeepAspectRatio));
    }
    const QImage loaded = reader.read();
    if (loaded.isNull()) {
        return {};
    }

    // Down to nothing much, smoothly, which averages the picture away and
    // leaves its colours where they were. This is the blur, and it is the
    // only costly thing this item ever does.
    return loaded.scaled(kAcross, kAcross, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
        .convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

void ArtworkBackdrop::setArtwork(const QUrl& artwork) {
    if (m_artwork == artwork) {
        return;
    }

    m_artwork = artwork;
    emit artworkChanged();

    m_previous = m_picture;
    m_picture = blurred(m_artwork);

    if (m_previous.isNull() && m_picture.isNull()) {
        m_turned = 1.0;
        update();
        return;
    }

    m_change.stop();
    m_change.start();
}

qreal ArtworkBackdrop::dim() const {
    return m_dim;
}

void ArtworkBackdrop::setDim(qreal dim) {
    if (qFuzzyCompare(m_dim, dim)) {
        return;
    }

    m_dim = dim;
    emit lookChanged();
    update();
}

void ArtworkBackdrop::paint(QPainter* painter) {
    if (m_picture.isNull() && m_previous.isNull()) {
        return;
    }

    const QRectF whole(0.0, 0.0, width(), height());
    if (whole.isEmpty()) {
        return;
    }

    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    const qreal through = std::clamp<qreal>(m_turned, 0.0, 1.0);

    // The one going out underneath and the one coming in over it, so that
    // a change of track is the backdrop turning into the next one rather
    // than blinking.
    if (!m_previous.isNull() && through < 1.0) {
        painter->setOpacity(1.0);
        painter->drawImage(whole, m_previous);
    }

    if (!m_picture.isNull()) {
        painter->setOpacity(m_previous.isNull() ? 1.0 : through);
        painter->drawImage(whole, m_picture);
    }

    // Darkened here rather than by whoever put this on screen, so that the
    // backdrop is one thing to draw instead of two.
    painter->setOpacity(1.0);
    painter->fillRect(whole, QColor(0, 0, 0, static_cast<int>(std::clamp(m_dim, 0.0, 1.0) * 255)));
}

}  // namespace lw::view
