#pragma once

#include <QKeySequence>
#include <QObject>
#include <QPointer>
#include <QScreen>
#include <QString>

#include <memory>

class QQuickView;

namespace lw::platform {
class IGlobalHotkey;
}  // namespace lw::platform

namespace lw::view {
class LyricsViewModel;
}  // namespace lw::view

namespace lw::app {

class Settings;

// A screen: the whole display given to the song, over everything else, until
// it is put away again.
//
// One key opens and closes it from whatever window the user is in. The window
// is made when it is asked for and thrown away when it is closed, with every
// picture and shader in it, so it costs nothing while it is not on.
class ScreenWindow : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)

    // Whether the key chosen is really being heard. False when another
    // application has it.
    Q_PROPERTY(bool keyWorks READ keyWorks NOTIFY keyWorksChanged)

    // Whether a key can be heard from other windows at all here.
    Q_PROPERTY(bool hasKeys READ hasKeys CONSTANT)

    // While a new key is being chosen the old one is let go, so that pressing
    // it is a choice like any other.
    Q_PROPERTY(bool choosingKey READ isChoosingKey WRITE setChoosingKey NOTIFY choosingKeyChanged)

public:
    // Both must outlive this. The key may be nothing.
    ScreenWindow(view::LyricsViewModel& model,
                 Settings& settings,
                 std::unique_ptr<platform::IGlobalHotkey> key,
                 QObject* parent = nullptr);
    ~ScreenWindow() override;

    [[nodiscard]] bool isOpen() const;
    [[nodiscard]] bool keyWorks() const;
    [[nodiscard]] bool hasKeys() const;
    [[nodiscard]] bool isChoosingKey() const;
    void setChoosingKey(bool choosing);

    // The display it opens on. None means the primary one.
    void setScreen(QScreen* screen);

    // Whether a song is playing, which is when the display is kept on.
    void setPlaying(bool playing);


    // The name of a key as the settings keep it, for a key just pressed, or
    // nothing for one that cannot be used: a letter alone would be taken from
    // everything the user types.
    Q_INVOKABLE [[nodiscard]] static QString keyFor(int key, int modifiers);

public slots:
    void show();
    void close();
    void toggle();

signals:
    void openChanged();
    void keyWorksChanged();
    void choosingKeyChanged();

private:
    void followSettings();
    void listen();
    void considerDisplay();

    view::LyricsViewModel& m_model;
    Settings& m_settings;
    std::unique_ptr<platform::IGlobalHotkey> m_key;
    std::unique_ptr<QQuickView> m_window;
    QPointer<QScreen> m_screen;

    QString m_listeningFor;
    bool m_keyWorks = false;
    bool m_choosingKey = false;
    bool m_playing = false;
    bool m_awake = false;
    // The keys that work in it are shown the first time it is opened.
    bool m_greeted = false;
};

}  // namespace lw::app
