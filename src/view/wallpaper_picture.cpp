#include "view/wallpaper_picture.h"

#include <QImageReader>
#include <QPainter>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QtGlobal>

#include <algorithm>

namespace lw::view {

QImage wallpaperAsItLies(const QString& path, const QColor& ground, const QSize& screen) {
    const qreal shrink = std::min(1.0, 1920.0 / std::max(1, screen.width()));
    const QSize size(std::max(2, qRound(screen.width() * shrink)),
                     std::max(2, qRound(screen.height() * shrink)));

    QImage picture;
    if (!path.isEmpty()) {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        // Turned a quarter by what its camera wrote, its sides change places
        // after it is read.
        const bool onItsSide = reader.transformation() & QImageIOHandler::TransformationRotate90;
        const QSize as = onItsSide ? size.transposed() : size;
        const QSize whole = reader.size();
        if (whole.isValid()) {
            reader.setScaledSize(whole.scaled(as, Qt::KeepAspectRatioByExpanding));
        }
        picture = reader.read();
    }

    // One colour needs no more than a few pixels of it, in the screen's shape
    // still, which is how a shader knows it.
    if (picture.isNull()) {
        QImage plain(size.scaled(64, 64, Qt::KeepAspectRatio).expandedTo(QSize(2, 2)),
                     QImage::Format_RGBA8888);
        plain.fill(ground.alpha() > 0 ? QColor(ground.rgb()) : QColor(18, 20, 28));
        return plain;
    }

    QImage laid(size, QImage::Format_RGBA8888_Premultiplied);
    laid.fill(ground.alpha() > 0 ? QColor(ground.rgb()) : QColor(Qt::black));
    QPainter painter(&laid);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    const QSizeF covering = QSizeF(picture.size()).scaled(QSizeF(size), Qt::KeepAspectRatioByExpanding);
    painter.drawImage(QRectF(QPointF((size.width() - covering.width()) / 2.0,
                                     (size.height() - covering.height()) / 2.0),
                             covering),
                      picture);
    painter.end();
    return laid.mirrored(false, true);
}

}  // namespace lw::view
