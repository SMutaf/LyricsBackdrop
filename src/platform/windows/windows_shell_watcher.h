#pragma once

#include <QObject>

#include <memory>

namespace lw::platform {

// Listens for the three things the shell does that the wallpaper host has to
// react to.
//
// It owns a hidden top level window of its own, for one reason: a window that
// has been parented into the desktop is no longer top level, and the messages
// below are broadcast to top level windows only. Without a window kept
// outside the desktop, none of them would ever arrive.
class WindowsShellWatcher : public QObject {
    Q_OBJECT

public:
    explicit WindowsShellWatcher(QObject* parent = nullptr);
    ~WindowsShellWatcher() override;

    [[nodiscard]] bool isListening() const;

signals:
    // Explorer was restarted, by a crash or by hand. Every window it owned is
    // gone, including the one the view was living in, so the view has to find
    // its way back in.
    void explorerRestarted();

    // The user changed their wallpaper.
    void wallpaperChanged();

    // A monitor was added, removed or resized.
    void displaysChanged();

    // The machine has woken from sleep. Everything the playback clock
    // believed about where the song had reached is meaningless now.
    void systemResumed();

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

}  // namespace lw::platform
