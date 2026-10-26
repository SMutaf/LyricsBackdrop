#pragma once

#include "view/lyrics_view_model.h"

#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QUrl>

#include <memory>

namespace lw::state {
class LocalSocketStateSource;
}  // namespace lw::state

namespace lw::kde {

// What the wallpaper plugin instantiates.
//
// The plugin runs inside the Plasma shell, in a different process from the
// application, so it reaches the application over a socket. This is the whole
// of that: a socket to connect to, and the same view model the window on
// Windows uses. Everything the plugin draws, it draws from this.
//
// It connects on its own and keeps trying. The shell and the application
// start and stop independently, and the plugin stays loaded across both, so
// there is no moment either can rely on the other being there.
class LyricsStream : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // The name the application serves on. Settable so the plugin's
    // configuration page can offer it, which matters when two of these are
    // ever run side by side.
    Q_PROPERTY(QString socketName READ socketName WRITE setSocketName NOTIFY socketNameChanged)

    // Everything the view reads. The same object the in-process view uses, so
    // the QML drawing the lyrics is the same file in both places.
    Q_PROPERTY(lw::view::LyricsViewModel* lyrics READ lyrics CONSTANT)

    Q_PROPERTY(bool connected READ isConnected NOTIFY connectedChanged)

    // The wallpaper the user had before switching to this plugin, which the
    // plugin draws underneath the lyrics so their desktop still looks like
    // their desktop.
    Q_PROPERTY(QUrl wallpaperUrl READ wallpaperUrl WRITE setWallpaperUrl NOTIFY wallpaperUrlChanged)

public:
    explicit LyricsStream(QObject* parent = nullptr);
    ~LyricsStream() override;

    [[nodiscard]] QString socketName() const;
    void setSocketName(const QString& socketName);

    [[nodiscard]] view::LyricsViewModel* lyrics();
    [[nodiscard]] bool isConnected() const;

    [[nodiscard]] QUrl wallpaperUrl() const;
    void setWallpaperUrl(const QUrl& url);

signals:
    void socketNameChanged();
    void connectedChanged();
    void wallpaperUrlChanged();

private:
    std::unique_ptr<state::LocalSocketStateSource> m_source;
    std::unique_ptr<view::LyricsViewModel> m_model;
    QString m_socketName;
};

}  // namespace lw::kde
