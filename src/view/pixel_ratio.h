#pragma once

#include <QObject>
#include <QPointer>
#include <QtQml/qqml.h>

class QQuickItem;
class QQuickWindow;

namespace lw::view {

// How many pixels of what an item is drawn on one of its own units is.
//
// For a window that is the display's own number, which is what QML's Screen
// says. For a picture drawn out of sight it is not: a picture to be shared is
// drawn finer than any display it was laid out for, and what draws itself
// into a texture first has to make that texture as fine as the picture.
//
// Attached, as Screen is: Pixels.ratio, inside any item.
class PixelRatio : public QObject {
    Q_OBJECT

    Q_PROPERTY(qreal ratio READ ratio NOTIFY ratioChanged)

public:
    explicit PixelRatio(QObject* object);

    [[nodiscard]] static PixelRatio* qmlAttachedProperties(QObject* object);

    [[nodiscard]] qreal ratio() const;

signals:
    void ratioChanged();

private:
    void follow(QQuickWindow* window);
    void ask();

    QPointer<QQuickWindow> m_window;
    qreal m_ratio = 1.0;
};

}  // namespace lw::view

QML_DECLARE_TYPEINFO(lw::view::PixelRatio, QML_HAS_ATTACHED_PROPERTIES)
