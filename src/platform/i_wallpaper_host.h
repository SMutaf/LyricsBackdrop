#pragma once

#include <QColor>
#include <QMargins>
#include <QObject>
#include <QRect>
#include <QString>
#include <QUrl>

class QScreen;
class QWindow;

namespace lw::platform {

// Puts the view where the wallpaper is: underneath the desktop icons, which
// stay on top and stay clickable.
//
// How that is done has nothing in common between desktops. On Windows a
// window is moved inside one of Explorer's own; on KDE the view is not a
// window at all but a plugin the desktop shell loads. What they share is what
// the application needs from them, which is this.
class IWallpaperHost : public QObject {
    Q_OBJECT

public:
    explicit IWallpaperHost(QObject* parent = nullptr) : QObject(parent) {}

    // Places the window on the desktop. Calling it again after an Explorer
    // restart, or after the window has been reparented away, puts it back.
    [[nodiscard]] virtual bool attach(QWindow* window) = 0;
    virtual void detach() = 0;
    [[nodiscard]] virtual bool isAttached() const = 0;

    // Which screen to cover. Nothing means the primary one, which is the
    // default the brief asks for.
    virtual void setTargetScreen(QScreen* screen) = 0;
    [[nodiscard]] virtual QRect targetGeometry() const = 0;

    // The user's own wallpaper, for the view to draw underneath the lyrics.
    // The view is living where the wallpaper would have been drawn, so it has
    // to draw it again.
    [[nodiscard]] virtual QUrl wallpaperImageUrl() const = 0;
    [[nodiscard]] virtual QColor desktopColor() const = 0;

    // False while something covers the desktop. Everything that animates
    // stops while it is.
    [[nodiscard]] virtual bool isDesktopVisible() const = 0;

    // Room the shell keeps in front of the wallpaper, such as a taskbar or
    // a panel. Words drawn there are drawn where nobody can read them, so
    // this is kept clear whatever the style says.
    //
    // Nothing by default, and not pure for that reason: a host that cannot
    // measure it should say nothing rather than guess at a number the layout
    // would then honour.
    [[nodiscard]] virtual QMargins safeAreaMargins() const {
        return {};
    }

    // Room the desktop's icons occupy. Kept apart from the above because the
    // user may decide the lyrics are allowed behind their icons, and they
    // may never decide the lyrics are allowed under the taskbar.
    [[nodiscard]] virtual QMargins iconAreaMargins() const {
        return {};
    }

    // What happened, in words, for a machine where this goes wrong.
    [[nodiscard]] virtual QString diagnostics() const = 0;

signals:
    void attachedChanged(bool attached);
    void wallpaperChanged();
    void desktopVisibleChanged(bool visible);
    void targetGeometryChanged();

    // The room to keep clear has changed, because the icons moved or the
    // screen did.
    void safeAreaChanged();

    // The machine woke from sleep. Whatever the playback clock believed is
    // meaningless now, and the player will say where the song really is.
    void systemResumed();
};

}  // namespace lw::platform
