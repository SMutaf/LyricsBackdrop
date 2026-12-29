#pragma once

#include <QColor>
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

    // Places the window on the desktop, where it covers the target screen and
    // goes on covering it. Best done before the window is shown. Calling it
    // again after an Explorer restart, or after the window has been reparented
    // away, puts it back.
    [[nodiscard]] virtual bool attach(QWindow* window) = 0;
    virtual void detach() = 0;
    [[nodiscard]] virtual bool isAttached() const = 0;

    // Which screen to cover. Nothing means the primary one, which is the
    // default the brief asks for.
    virtual void setTargetScreen(QScreen* screen) = 0;
    // The screen as Qt counts it, which is not in real pixels where the
    // desktop is set to show everything larger.
    [[nodiscard]] virtual QRect targetGeometry() const = 0;

    // The user's own wallpaper, for the view to draw underneath the lyrics.
    // The view is living where the wallpaper would have been drawn, so it has
    // to draw it again.
    [[nodiscard]] virtual QUrl wallpaperImageUrl() const = 0;
    [[nodiscard]] virtual QColor desktopColor() const = 0;

    // False while something covers the desktop. Everything that animates
    // stops while it is.
    [[nodiscard]] virtual bool isDesktopVisible() const = 0;

    // Whether it is covered by a game or a film, which wants the machine to
    // itself, rather than by a window somebody works in and is back from in a
    // moment. What takes time to begin again goes on behind the second.
    [[nodiscard]] virtual bool isScreenTaken() const {
        return !isDesktopVisible();
    }

    // What happened, in words, for a machine where this goes wrong.
    [[nodiscard]] virtual QString diagnostics() const = 0;

    // Whether a maximised window counts as covering the desktop as well. Not
    // unless it is asked for.
    virtual void setPausesBehindWindows(bool pauses) {
        Q_UNUSED(pauses)
    }

signals:
    void attachedChanged(bool attached);
    void wallpaperChanged();
    // Either of the two above changed.
    void desktopVisibleChanged(bool visible);
    void targetGeometryChanged();

    // The machine woke from sleep. Whatever the playback clock believed is
    // meaningless now, and the player will say where the song really is.
    void systemResumed();
};

}  // namespace lw::platform
