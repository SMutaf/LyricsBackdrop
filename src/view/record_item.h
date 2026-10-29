#pragma once

#include <QColor>
#include <QImage>
#include <QQuickPaintedItem>
#include <QUrl>
#include <QVariantAnimation>
#include <QtGlobal>

class QPainter;

namespace lw::view {

// The record itself: the disc, its grooves and the paper label in the middle.
//
// It is painted once and turned by the graphics card after that. A record is
// the same picture at every angle, so painting it again as it turns would be
// the same work sixty times a second for a picture nobody could tell apart.
// Whatever does not turn with it — the light across it, the needle — is drawn
// over it by whoever puts this on screen.
//
// The grooves are what make it read as a record rather than a dark circle:
// a few hundred rings, each a fraction of a pixel of difference, which is
// exactly the kind of thing a painter does well once and a shader would have
// to do every frame.
class RecordItem : public QQuickPaintedItem {
    Q_OBJECT

    // The vinyl, and the paper in the middle of it.
    Q_PROPERTY(QColor discColor READ discColor WRITE setDiscColor NOTIFY lookChanged)
    Q_PROPERTY(QColor labelColor READ labelColor WRITE setLabelColor NOTIFY lookChanged)

    // How much of the record the paper label takes up, so that whatever is
    // put on the label is the size of the label without knowing how the
    // record was painted.
    Q_PROPERTY(qreal labelShare READ labelShare CONSTANT)

    // The album art, which goes on the label. An empty URL leaves the paper
    // the record was painted with.
    //
    // A new one does not replace the old one at once: the two are drawn over
    // each other for a moment, so that a track change is a record being
    // changed rather than a picture being swapped.
    Q_PROPERTY(QUrl artwork READ artwork WRITE setArtwork NOTIFY artworkChanged)

public:
    // How much of the record the label takes up, and the spindle hole in the
    // middle of that. A seven-inch single's label is about a third of it.
    static constexpr qreal kLabelShare = 0.34;
    static constexpr qreal kSpindleShare = 0.035;

    explicit RecordItem(QQuickItem* parent = nullptr);

    [[nodiscard]] QColor discColor() const;
    void setDiscColor(const QColor& color);

    [[nodiscard]] QColor labelColor() const;
    void setLabelColor(const QColor& color);

    [[nodiscard]] qreal labelShare() const {
        return kLabelShare;
    }

    [[nodiscard]] QUrl artwork() const;
    void setArtwork(const QUrl& artwork);

    void paint(QPainter* painter) override;

signals:
    void lookChanged();
    void artworkChanged();

private:
    // Draws a picture over the label, cut to it and filling it.
    void paintLabel(QPainter* painter,
                    const QImage& picture,
                    const QPointF& middle,
                    qreal radius,
                    qreal howMuch) const;

    QColor m_discColor{QStringLiteral("#121215")};
    QColor m_labelColor{QStringLiteral("#b9a07c")};

    QUrl m_artwork;
    QImage m_picture;
    QImage m_previous;

    // How far through the change from one picture to the next, from the old
    // one to the new one.
    qreal m_turned = 1.0;
    QVariantAnimation m_change;
};

}  // namespace lw::view
