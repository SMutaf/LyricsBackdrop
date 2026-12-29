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
// A maximised window leaves only the taskbar, and counts as well where the
// user has asked for it.
//
// Nothing is polled. Windows reports a change of foreground window, and the
// window that has the foreground is watched for moving or resizing, which is
// how a window that goes full screen without ever losing focus is caught. A
// maximised window need not have the foreground to cover, so the one that does
// is watched as well, for closing, hiding or shrinking.
class FullscreenWatcher : public QObject {
    Q_OBJECT

public:
    explicit FullscreenWatcher(QObject* parent = nullptr);
    ~FullscreenWatcher() override;

    // The screen to judge, in real pixels. Something filling another monitor
    // does not cover this one.
    void setMonitorRect(const QRect& rect);
    [[nodiscard]] QRect monitorRect() const;

    // Off to begin with.
    void setCountsMaximised(bool counts);

    [[nodiscard]] bool isDesktopVisible() const;

    // Whether something has the whole screen, the taskbar's part included.
    [[nodiscard]] bool isScreenTaken() const;

    // Looks again now, for a caller that has reason to believe the answer
    // changed without Windows saying so.
    void reevaluate();

    // Whether the window is one the shell lays over the screen in passing: the
    // taskbar, the choice between the windows of a program, the switcher. Some
    // are as large as the display with a small panel in the middle, and look
    // like a game to anybody who only measures them. They cover nothing, but
    // what is under them may.
    [[nodiscard]] static bool isShellPanel(quintptr window);

signals:
    // Either of the two changed.
    void desktopVisibleChanged(bool visible);

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

}  // namespace lw::platform
