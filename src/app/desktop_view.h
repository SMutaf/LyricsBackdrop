#pragma once

#include <QMetaObject>
#include <QObject>
#include <QPointer>
#include <QScreen>
#include <QString>

#include <memory>

class QQuickView;

namespace lw::platform {
class IWallpaperHost;
}  // namespace lw::platform

namespace lw::view {
class LyricsViewModel;
}  // namespace lw::view

namespace lw::app {

// The lyrics on the desktop.
//
// It is a window holding the shared view, placed by whatever the platform's
// wallpaper host does with it. On a desktop where the host places nothing,
// because the view is a plugin the shell loads, this does nothing and says
// so: there is no window to put anywhere.
class DesktopView : public QObject {
    Q_OBJECT

public:
    DesktopView(view::LyricsViewModel& model,
                platform::IWallpaperHost* host,
                QObject* parent = nullptr);
    ~DesktopView() override;

    // Creates the window and places it. False means the view is not on the
    // desktop, and `reason` says why.
    [[nodiscard]] bool show(QString& reason);

    // The screen the lyrics are on; none is the primary one.
    void setScreen(QScreen* screen);

private:
    void followWallpaper();

    // Tells the view how much of its screen the taskbar leaves, now and
    // whenever that changes.
    void followRoom();

    view::LyricsViewModel& m_model;
    platform::IWallpaperHost* m_host = nullptr;
    std::unique_ptr<QQuickView> m_window;
    QPointer<QScreen> m_screen;
    QMetaObject::Connection m_roomChanged;
};

}  // namespace lw::app
