#pragma once

#include <QColor>
#include <QList>
#include <QPointF>
#include <QQuickItem>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QtGlobal>

#include <vector>

namespace lw::view {

// A few thousand motes that gather into words.
//
// Each has a place it drifts about, and in every line a letter it goes to: it
// sets out as its word is sung and drifts off again when the line is over.
// Where each of them is follows from where the song is and nothing else, so a
// song moved along is drawn where it is now and nothing has to be caught up.
//
// They are squares of a few pixels in one piece of geometry, worked out for
// every frame here and drawn in one go.
class WordDustItem : public QQuickItem {
    Q_OBJECT

    // Where the song is, in seconds, and how long everything takes against
    // how long it is meant to.
    Q_PROPERTY(qreal now READ now WRITE setNow NOTIFY nowChanged)
    Q_PROPERTY(qreal pace READ pace WRITE setPace NOTIFY lookChanged)

    // The lines there are motes for: each a map of `line`, its number; `out`,
    // when it is over; and `words`, a list of maps of `t`, the text, `x` and
    // `y`, its middle from the middle of this item, `size`, the size of its
    // type, and `comes`, when it is sung.
    Q_PROPERTY(QVariantList lines READ lines WRITE setLines NOTIFY linesChanged)

    Q_PROPERTY(QString family READ family WRITE setFamily NOTIFY linesChanged)
    Q_PROPERTY(int weight READ weight WRITE setWeight NOTIFY linesChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)

    // The cover they are while nothing is sung, how much of the way to it
    // they are, and how large it is.
    Q_PROPERTY(QUrl cover READ cover WRITE setCover NOTIFY coverChanged)
    Q_PROPERTY(qreal coverShown READ coverShown WRITE setCoverShown NOTIFY lookChanged)
    Q_PROPERTY(qreal coverSide READ coverSide WRITE setCoverSide NOTIFY lookChanged)

public:
    // How many motes there are, and how many of them a line may use: some are
    // always left adrift.
    static constexpr int kMotes = 3000;
    static constexpr int kMostInALine = 2500;

    // How many dots across the cover is.
    static constexpr int kCoverDots = 54;

    explicit WordDustItem(QQuickItem* parent = nullptr);

    [[nodiscard]] qreal now() const;
    void setNow(qreal now);

    [[nodiscard]] qreal pace() const;
    void setPace(qreal pace);

    [[nodiscard]] QVariantList lines() const;
    void setLines(const QVariantList& lines);

    [[nodiscard]] QString family() const;
    void setFamily(const QString& family);

    [[nodiscard]] int weight() const;
    void setWeight(int weight);

    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);

    [[nodiscard]] QUrl cover() const;
    void setCover(const QUrl& cover);

    [[nodiscard]] qreal coverShown() const;
    void setCoverShown(qreal shown);

    [[nodiscard]] qreal coverSide() const;
    void setCoverSide(qreal side);

    // How many motes the line with that number has, for a test.
    [[nodiscard]] int motesIn(int line) const;

signals:
    void nowChanged();
    void lookChanged();
    void linesChanged();
    void coverChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* node, UpdatePaintNodeData* data) override;

private:
    // One mote as it is drawn this frame.
    struct Mote {
        float x = 0;
        float y = 0;
        float side = 0;
        float red = 0;
        float green = 0;
        float blue = 0;
        float alpha = 0;
    };

    // Where in a line a mote goes, from the middle of the item, and when.
    struct Spot {
        float x = 0;
        float y = 0;
        float comes = 0;
    };

    struct Line {
        QVariantMap told;
        QList<Spot> spots;
        int number = 0;
        qreal out = 0;

        // How far apart its spots are, which is how large a mote is on one.
        float step = 0;
    };

    struct CoverDot {
        float red = 0;
        float green = 0;
        float blue = 0;
        float light = 0;
    };

    [[nodiscard]] Line spotted(const QVariantMap& told) const;
    void gather();
    void readCover();
    void workOut();

    qreal m_now = 0;
    qreal m_pace = 1;
    QVariantList m_told;
    QList<Line> m_lines;
    QString m_family;
    int m_weight = 400;
    QColor m_color{Qt::white};
    QUrl m_cover;
    std::vector<CoverDot> m_coverDots;
    qreal m_coverShown = 0;
    qreal m_coverSide = 300;

    std::vector<Mote> m_motes;
};

}  // namespace lw::view
