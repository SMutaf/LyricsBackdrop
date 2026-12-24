#pragma once

#include "audio/simulated_rhythm_source.h"
#include "view/lyrics_view_model.h"

#include <QColor>
#include <QJsonObject>
#include <QObject>
#include <QSize>
#include <QTimer>
#include <QUrl>

#include <memory>

namespace lw::state {
class InProcessStateSource;
class LyricsStatePublisher;
}  // namespace lw::state

namespace lw::app {

// The song the style editor shows.
//
// It is the real view component, drawing the real style document over the
// user's real wallpaper. What it is not is the real song: the words are
// invented placeholders on a loop, so that the editor shows the same thing
// every time it is opened and whatever happens to be playing is nobody's
// business while they are choosing a colour.
//
// The loop is the one timer in the application that is not driven by the
// music, and it runs only while the editor window is on screen.
class StylePreview : public QObject {
    Q_OBJECT

    // What the view reads, exactly as it does on the desktop.
    Q_PROPERTY(lw::view::LyricsViewModel* lyrics READ lyrics CONSTANT)

    // The size of the screen the lyrics will really be on. The preview draws
    // at that size and is scaled down as a whole, so a margin in pixels looks
    // here like it will look there.
    Q_PROPERTY(QSize screenSize READ screenSize NOTIFY screenSizeChanged)

    Q_PROPERTY(bool running READ isRunning WRITE setRunning NOTIFY runningChanged)

    // Whether the real desktop's icons are drawn over the preview. Kept
    // here rather than in the style, because it is about looking at the
    // preview rather than about how the lyrics look.
    Q_PROPERTY(bool showIcons READ showsIcons WRITE setShowIcons NOTIFY showIconsChanged)

    // Whether the user's wallpaper is drawn under the preview. Off until
    // asked for: a wallpaper is a photograph of many megapixels, and the
    // window is quicker to open and to scroll without it.
    Q_PROPERTY(bool showWallpaper READ showsWallpaper WRITE setShowWallpaper NOTIFY
                   showWallpaperChanged)

    // The placeholder song's invented rhythm, for whatever in the window
    // wants to move with the preview: the level meters across the top.
    Q_PROPERTY(lw::core::IRhythmSource* rhythm READ rhythm CONSTANT)

    // Where the pictures of the gallery's cards are kept between runs, so
    // that opening the themes shows pictures rather than starting every
    // theme to take one.
    Q_PROPERTY(QUrl previewFolder READ previewFolder CONSTANT)

public:
    // Long enough to watch a line arrive and settle, short enough that a
    // change to the timing can be judged without waiting for a song.
    static constexpr int kLineIntervalMs = 2600;

    explicit StylePreview(QObject* parent = nullptr);
    ~StylePreview() override;

    [[nodiscard]] view::LyricsViewModel* lyrics();

    // The beat the preview invents, for whoever else is drawing this same
    // placeholder song: a card showing a theme follows it rather than
    // inventing a beat of its own.
    [[nodiscard]] core::IRhythmSource* rhythm();
    [[nodiscard]] QUrl previewFolder() const;

    // Whether a picture of a card is already kept at this address.
    Q_INVOKABLE [[nodiscard]] bool isKept(const QUrl& file) const;

    [[nodiscard]] QSize screenSize() const;
    void setScreenSize(const QSize& size);

    [[nodiscard]] bool isRunning() const;
    void setRunning(bool running);

    [[nodiscard]] bool showsIcons() const;
    void setShowIcons(bool show);

    [[nodiscard]] bool showsWallpaper() const;
    void setShowWallpaper(bool show);

    // Whether the placeholder song says when each of its words is sung, so
    // that the preview moves the way the desktop does for a song that does.
    // It does until told otherwise.
    void setWordByWord(bool enabled);

    // How long a line stays. Replaceable so that a test does not have to sit
    // through a song to watch the loop go round.
    void setLineIntervalMs(int intervalMs);

    // Which line the loop is showing, for a test that has to know.
    [[nodiscard]] int activeLine() const;

    // The look to draw, as the application is publishing it.
    void setStyle(const QJsonObject& style);

    // The wallpaper underneath, which is the user's own.
    void setWallpaper(const QUrl& url, const QColor& desktopColor);

    // The colour borrowed from the album art of whatever is really playing,
    // so that turning that option on shows what it will actually do.
    void setAccentColor(const QString& color);

signals:
    void screenSizeChanged();
    void runningChanged();
    void showIconsChanged();
    void showWallpaperChanged();

private:
    void step();

    std::unique_ptr<state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<state::InProcessStateSource> m_source;
    std::unique_ptr<view::LyricsViewModel> m_model;

    QTimer m_timer;

    // The beat the preview moves to. Invented, because what is playing
    // while somebody designs is usually nothing, and a scene that stands
    // still cannot be judged.
    audio::SimulatedRhythmSource m_rhythm;

    QSize m_screenSize;
    QUrl m_previewFolder;
    bool m_showIcons = true;
    bool m_showWallpaper = false;
    QUrl m_wallpaperUrl;
    int m_line = -1;
};

}  // namespace lw::app
