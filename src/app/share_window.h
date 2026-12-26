#pragma once

#include "app/chosen_key.h"
#include "app/share_picture.h"

#include <QColor>
#include <QObject>
#include <QPointer>
#include <QScreen>
#include <QString>
#include <QUrl>

#include <memory>

class QQuickView;

namespace lw::platform {
class IGlobalHotkey;
}  // namespace lw::platform

namespace lw::state {
class LyricsStatePublisher;
}  // namespace lw::state

namespace lw::app {

class Settings;

// The window a picture of the song is made in, to be shared: the picture, the
// line in it and its shape, and a button to copy it and one to save it.
//
// One key opens it from whatever window the user is in, with what is on at
// that moment. Made when it is asked for and thrown away when it is closed,
// as the full screen is, with everything the picture was drawn with.
class ShareWindow : public QObject {
    Q_OBJECT

    // The key that opens it. See ChosenKey.
    Q_PROPERTY(bool keyWorks READ keyWorks NOTIFY keyWorksChanged)
    Q_PROPERTY(bool hasKeys READ hasKeys CONSTANT)
    Q_PROPERTY(bool choosingKey READ isChoosingKey WRITE setChoosingKey NOTIFY choosingKeyChanged)

public:
    // Both must outlive this. The key may be nothing.
    ShareWindow(const state::LyricsStatePublisher& live,
                Settings& settings,
                std::unique_ptr<platform::IGlobalHotkey> key,
                QObject* parent = nullptr);
    ~ShareWindow() override;

    [[nodiscard]] bool isOpen() const;
    [[nodiscard]] bool keyWorks() const;
    [[nodiscard]] bool hasKeys() const;
    [[nodiscard]] bool isChoosingKey() const;
    void setChoosingKey(bool choosing);

    // What the picture is made in, while the window is open.
    [[nodiscard]] SharePicture* picture() const;

    // The display the lyrics are on, and what is behind them there.
    void setScreen(QScreen* screen);
    void setGround(const QUrl& wallpaper, const QColor& desktopColor);

    // Whether a full-screen screen is on, which is then what is shared.
    void setFullScreen(bool on);

public slots:
    // What is on now: the full screen if one is, or the card or the words on
    // the wallpaper.
    void show();

    // The full-screen screen that is chosen, whether it is on or not.
    void showScreen();
    void close();

signals:
    void openChanged();
    void keyWorksChanged();
    void choosingKeyChanged();

private:
    void open(bool screen);

    const state::LyricsStatePublisher& m_live;
    Settings& m_settings;
    ChosenKey m_key;

    QPointer<QScreen> m_screen;
    QUrl m_wallpaper;
    QColor m_desktopColor = Qt::transparent;
    bool m_fullScreen = false;

    std::unique_ptr<SharePicture> m_picture;
    std::unique_ptr<QQuickView> m_window;
};

}  // namespace lw::app
