#include "view/pixel_ratio.h"

#include <QEvent>
#include <QGuiApplication>
#include <QQuickItem>
#include <QQuickWindow>
#include <QScreen>

namespace lw::view {
namespace {

// Hears a window being told that its display draws finer or coarser than
// before. One for each window, whatever number of items ask about it.
class RatioWatch final : public QObject {
    Q_OBJECT

public:
    explicit RatioWatch(QQuickWindow* window) : QObject(window) {
        window->installEventFilter(this);
        connect(window, &QWindow::screenChanged, this, &RatioWatch::changed);
    }

    [[nodiscard]] static RatioWatch* of(QQuickWindow* window) {
        auto* watch = window->findChild<RatioWatch*>(Qt::FindDirectChildrenOnly);
        return watch != nullptr ? watch : new RatioWatch(window);
    }

signals:
    void changed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::DevicePixelRatioChange) {
            // Once the window has taken it in itself.
            QMetaObject::invokeMethod(this, &RatioWatch::changed, Qt::QueuedConnection);
        }
        return QObject::eventFilter(watched, event);
    }
};

}  // namespace

PixelRatio::PixelRatio(QObject* object) : QObject(object) {
    if (auto* item = qobject_cast<QQuickItem*>(object)) {
        connect(item, &QQuickItem::windowChanged, this, &PixelRatio::follow);
        follow(item->window());
    } else {
        ask();
    }
}

PixelRatio* PixelRatio::qmlAttachedProperties(QObject* object) {
    return new PixelRatio(object);
}

qreal PixelRatio::ratio() const {
    return m_ratio;
}

void PixelRatio::follow(QQuickWindow* window) {
    if (m_window != nullptr && m_window != window) {
        disconnect(RatioWatch::of(m_window), nullptr, this, nullptr);
    }
    if (window != nullptr && m_window != window) {
        connect(RatioWatch::of(window), &RatioWatch::changed, this, &PixelRatio::ask);
    }
    m_window = window;
    ask();
}

void PixelRatio::ask() {
    const QScreen* screen = QGuiApplication::primaryScreen();
    const qreal ratio = m_window != nullptr ? m_window->effectiveDevicePixelRatio()
                        : screen != nullptr ? screen->devicePixelRatio()
                                            : 1.0;
    if (ratio <= 0.0 || qFuzzyCompare(ratio, m_ratio)) {
        return;
    }
    m_ratio = ratio;
    emit ratioChanged();
}

}  // namespace lw::view

#include "pixel_ratio.moc"
