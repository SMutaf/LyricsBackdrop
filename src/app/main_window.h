#pragma once

#include <QObject>
#include <QRect>
#include <QSize>
#include <QString>
#include <QTimer>

#include <memory>

class QQuickView;

namespace lw::app {

class DesktopIconModel;
class ScreenWindow;
class ShareWindow;
class Settings;
class SettingsPage;
class StyleEditor;
class StylePreview;
class LyricStyleModel;
class ThemeModel;

// The application's window. There is one.
//
// Everything a person can change is in it: how the lyrics look, and every
// setting besides. Two windows would mean two places to look for one thing,
// and a question like "where do I turn the notifications off" would have an
// answer that depends on which window happens to be open.
//
// It owns a window and nothing else. What a style contains is the document's
// business, what the controls are is the editor's, what the preview shows is
// the preview's, and what a setting means is the settings'.
class MainWindow : public QObject {
    Q_OBJECT

public:
    // The sections it can be opened at. The screens are where it opens when
    // nothing in particular was asked for; the look and the settings are where
    // the tray's own entries for them go.
    static constexpr const char* kScreens = "screens";
    static constexpr const char* kThemes = "themes";
    static constexpr const char* kSettings = "sync";

    // All of them must outlive this window.
    MainWindow(StyleEditor& editor,
               StylePreview& preview,
               ThemeModel& themes,
               LyricStyleModel& lyricStyles,
               LyricStyleModel& cardStyles,
               Settings& settings,
               SettingsPage& page,
               DesktopIconModel& icons,
               ScreenWindow& screens,
               ShareWindow& share,
               QObject* parent = nullptr);
    ~MainWindow() override;

    // Brings it up at a section, building it if it is not open. A window
    // nobody has opened costs nothing, and neither does one that has been
    // closed: it is taken down again, with the galleries and everything else
    // it had in memory, and a moment later the room that took is given back to
    // the system. Where it stood and how large it was are kept.
    void show(const QString& section);

    // As large as asked for, or as there is room for: a laptop's display is
    // often smaller than this window would like to be.
    [[nodiscard]] static QSize fitting(const QSize& wanted, const QSize& room);

    [[nodiscard]] bool isVisible() const;

    // Open on the screen: shown and not put away in the taskbar. While it
    // is, the wallpaper rests, since the preview is showing the same thing.
    [[nodiscard]] bool isOpen() const;

signals:
    void openChanged(bool open);

private:
    [[nodiscard]] bool build();
    void takeDown();

    StyleEditor& m_editor;
    StylePreview& m_preview;
    ThemeModel& m_themes;
    LyricStyleModel& m_lyricStyles;
    LyricStyleModel& m_cardStyles;
    Settings& m_settings;
    SettingsPage& m_page;
    DesktopIconModel& m_icons;
    ScreenWindow& m_screens;
    ShareWindow& m_share;
    std::unique_ptr<QQuickView> m_window;

    // How it was when it was last closed. No place means it never was.
    QRect m_place;
    bool m_maximised = false;

    // Runs out a moment after a closing.
    QTimer m_closed{this};
};

}  // namespace lw::app
