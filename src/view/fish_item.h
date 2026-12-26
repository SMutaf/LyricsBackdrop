#pragma once

#include "view/flat_shapes.h"

#include <QColor>
#include <QPointF>
#include <QQuickItem>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QtGlobal>

#include <array>
#include <vector>

namespace lw::view {

// A fish seen from above, drawn flat: no face, no scales, only what makes a
// shape swim.
//
// It is one line, its back, bent along the way it has just swum and by the
// beat of its tail, and each look is a way of hanging flat shapes on that
// line, so that all of them turn as it turns:
//
//  - leaves: a few large ones, thin enough to see one through the other.
//  - paper: two sheets cut with scissors, the lower one seen in the cuts.
//  - threads: one bundle, tight at the snout and the root of the tail and
//    loose everywhere else.
//
// Where it is and how it is bent follow from the time and nothing else. It is
// lit by what is around it: by four lamps, or by the part of the wallpaper it
// is over.
class FishItem : public QQuickItem {
    Q_OBJECT

    Q_PROPERTY(QString look READ look WRITE setLook NOTIFY lookChanged)

    // How long it has been swimming, in seconds.
    Q_PROPERTY(qreal time READ time WRITE setTime NOTIFY timeChanged)

    // The middle of its way, how far it goes from there to the sides and up
    // and down, and how long its body is, in this item's pixels. How fast it
    // goes round, and whether the way stands on its end, for a display that
    // does.
    Q_PROPERTY(QPointF middle READ middle WRITE setMiddle NOTIFY wayChanged)
    Q_PROPERTY(QSizeF roam READ roam WRITE setRoam NOTIFY wayChanged)
    Q_PROPERTY(qreal length READ length WRITE setLength NOTIFY wayChanged)
    Q_PROPERTY(qreal pace READ pace WRITE setPace NOTIFY wayChanged)
    Q_PROPERTY(bool upright READ upright WRITE setUpright NOTIFY wayChanged)

    // The three colours it is made of; the shades between follow from them.
    Q_PROPERTY(QColor body READ body WRITE setBody NOTIFY lookChanged)
    Q_PROPERTY(QColor fins READ fins WRITE setFins NOTIFY lookChanged)
    Q_PROPERTY(QColor tips READ tips WRITE setTips NOTIFY lookChanged)

    // How strongly it answers the light, and how large a pixel of the display
    // is in this item's.
    Q_PROPERTY(qreal bright READ bright WRITE setBright NOTIFY lookChanged)
    Q_PROPERTY(qreal pixel READ pixel WRITE setPixel NOTIFY lookChanged)

    // The lamps, each a vector of where it is, how far it reaches and how
    // strong it is, with a colour for each, and what is left between them.
    // None: it is lit by the wallpaper.
    Q_PROPERTY(QVariantList lamps READ lamps WRITE setLamps NOTIFY lightChanged)
    Q_PROPERTY(QVariantList lights READ lights WRITE setLights NOTIFY lightChanged)
    Q_PROPERTY(QColor dark READ dark WRITE setDark NOTIFY lightChanged)

    // The wallpaper under this item, the colour behind it, and the shape of
    // the screen it lies on.
    Q_PROPERTY(QUrl wallpaper READ wallpaper WRITE setWallpaper NOTIFY wallpaperChanged)
    Q_PROPERTY(QColor wallpaperGround READ wallpaperGround WRITE setWallpaperGround NOTIFY wallpaperChanged)
    Q_PROPERTY(QSize screenSize READ screenSize WRITE setScreenSize NOTIFY wallpaperChanged)

public:
    explicit FishItem(QQuickItem* parent = nullptr);

    [[nodiscard]] QString look() const;
    void setLook(const QString& look);
    [[nodiscard]] qreal time() const;
    void setTime(qreal time);
    [[nodiscard]] QPointF middle() const;
    void setMiddle(const QPointF& middle);
    [[nodiscard]] QSizeF roam() const;
    void setRoam(const QSizeF& roam);
    [[nodiscard]] qreal length() const;
    void setLength(qreal length);
    [[nodiscard]] qreal pace() const;
    void setPace(qreal pace);
    [[nodiscard]] bool upright() const;
    void setUpright(bool upright);
    [[nodiscard]] QColor body() const;
    void setBody(const QColor& body);
    [[nodiscard]] QColor fins() const;
    void setFins(const QColor& fins);
    [[nodiscard]] QColor tips() const;
    void setTips(const QColor& tips);
    [[nodiscard]] qreal bright() const;
    void setBright(qreal bright);
    [[nodiscard]] qreal pixel() const;
    void setPixel(qreal pixel);
    [[nodiscard]] QVariantList lamps() const;
    void setLamps(const QVariantList& lamps);
    [[nodiscard]] QVariantList lights() const;
    void setLights(const QVariantList& lights);
    [[nodiscard]] QColor dark() const;
    void setDark(const QColor& dark);
    [[nodiscard]] QUrl wallpaper() const;
    void setWallpaper(const QUrl& wallpaper);
    [[nodiscard]] QColor wallpaperGround() const;
    void setWallpaperGround(const QColor& ground);
    [[nodiscard]] QSize screenSize() const;
    void setScreenSize(const QSize& size);

    // Where its snout is at that time, for what gives way to it.
    [[nodiscard]] Q_INVOKABLE QPointF placeAt(qreal time) const;

    // The light there, for a test.
    [[nodiscard]] QColor lightAt(const QPointF& place) const;
    [[nodiscard]] bool hasWallpaper() const;

signals:
    void lookChanged();
    void timeChanged();
    void wayChanged();
    void lightChanged();
    void wallpaperChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* node, UpdatePaintNodeData* data) override;

private:
    struct Lamp {
        qreal x = 0.0;
        qreal y = 0.0;
        qreal reach = 1.0;
        qreal strength = 0.0;
        Tint colour;
    };

    void readLamps();
    void readWallpaper();
    [[nodiscard]] Tint around(qreal x, qreal y) const;
    [[nodiscard]] Tint lit(const Tint& own, const Tint& light) const;

    QString m_look = QStringLiteral("leaves");
    qreal m_time = 0.0;
    QPointF m_middle;
    QSizeF m_roam{100.0, 50.0};
    qreal m_length = 100.0;
    qreal m_pace = 0.25;
    bool m_upright = false;
    QColor m_body{QStringLiteral("#2a5cf0")};
    QColor m_fins{QStringLiteral("#e8541c")};
    QColor m_tips{QStringLiteral("#ffb52e")};
    qreal m_bright = 1.0;
    qreal m_pixel = 1.0;

    QVariantList m_lampsTold;
    QVariantList m_lightsTold;
    std::vector<Lamp> m_lamps;
    QColor m_dark{Qt::black};

    QUrl m_wallpaper;
    QColor m_wallpaperGround;
    QSize m_screenSize;
    int m_wallpaperAsked = 0;

    // The wallpaper's light, very small and very soft, by rows from the top.
    static constexpr int kAcross = 48;
    static constexpr int kDown = 27;
    std::vector<Tint> m_field;

    FlatShapes m_shapes;
};

}  // namespace lw::view
