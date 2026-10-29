#pragma once

#include <QColor>
#include <QQuickPaintedItem>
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

    void paint(QPainter* painter) override;

signals:
    void lookChanged();

private:
    QColor m_discColor{QStringLiteral("#121215")};
    QColor m_labelColor{QStringLiteral("#b9a07c")};
};

}  // namespace lw::view
