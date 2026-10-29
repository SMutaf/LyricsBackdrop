#pragma once

#include <QImage>
#include <QQuickPaintedItem>
#include <QUrl>
#include <QVariantAnimation>
#include <QtGlobal>

class QPainter;

namespace lw::view {

// The album art again, far too blurred to make out, behind the thing it
// came from.
//
// The blur is done once, when the track changes, by shrinking the picture
// to a few pixels across and letting the painter stretch it back out. That
// is a blur of exactly the kind wanted here — nothing of the picture left
// but its colours and where they are — and it costs one small scale per
// track rather than a pass over the screen every frame. A real blur would
// want a shader, and this has to work on machines that have none.
//
// It is darkened as it is drawn, because a backdrop that competes with the
// words in front of it is not a backdrop.
class ArtworkBackdrop : public QQuickPaintedItem {
    Q_OBJECT

    // The picture. An empty URL draws nothing at all.
    Q_PROPERTY(QUrl artwork READ artwork WRITE setArtwork NOTIFY artworkChanged)

    // How dark it is drawn, from the picture's own colours to black.
    Q_PROPERTY(qreal dim READ dim WRITE setDim NOTIFY lookChanged)

public:
    // How many pixels across the picture is kept. Small enough that nothing
    // of the picture survives but its colours; big enough that a cover with
    // a light half and a dark half still has both.
    static constexpr int kAcross = 12;

    // How long one picture takes to become the next.
    static constexpr int kChangeMs = 600;

    explicit ArtworkBackdrop(QQuickItem* parent = nullptr);

    [[nodiscard]] QUrl artwork() const;
    void setArtwork(const QUrl& artwork);

    [[nodiscard]] qreal dim() const;
    void setDim(qreal dim);

    void paint(QPainter* painter) override;

signals:
    void artworkChanged();
    void lookChanged();

private:
    // The picture, shrunk to nothing much. Everything expensive about this
    // item happens here, once a track.
    [[nodiscard]] static QImage blurred(const QUrl& artwork);

    QUrl m_artwork;
    QImage m_picture;
    QImage m_previous;

    // How far through the change from one picture to the next.
    qreal m_turned = 1.0;
    QVariantAnimation m_change;

    qreal m_dim = 0.55;
};

}  // namespace lw::view
