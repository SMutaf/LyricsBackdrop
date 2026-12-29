#pragma once

#include <QObject>
#include <QRect>

#include <memory>

namespace lw::platform {

// Reports whether the desktop can actually be seen.
//
// A game or a video filling the screen hides the wallpaper completely, and
// drawing lyrics behind it would cost a frame for every line, every
// animation, for as long as it lasts. The view stops entirely while this says
// the desktop is covered, which is the single largest thing the application
// does for a machine it lives on all day.
//
// Nothing is polled. Windows reports a change of foreground window, and the
// window that has the foreground is watched for moving or resizing, which is
// how a window that goes full screen without ever losing focus is caught.
class FullscreenWatcher : public QObject {
    Q_OBJECT

public:
    explicit FullscreenWatcher(QObject* parent = nullptr);
    ~FullscreenWatcher() override;

    // The screen to judge, in real pixels. Something filling another monitor
    // does not cover this one.
    void setMonitorRect(const QRect& rect);
    [[nodiscard]] QRect monitorRect() const;

    [[nodiscard]] bool isDesktopVisible() const;

    // Looks again now, for a caller that has reason to believe the answer
    // changed without Windows saying so.
    void reevaluate();

signals:
    void desktopVisibleChanged(bool visible);

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

}  // namespace lw::platform
