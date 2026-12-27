#pragma once

#include "app/artwork_file.h"
#include "app/settings.h"
#include "app/single_instance.h"
#include "artwork/cover_enlarger.h"
#include "classifier/content_class.h"
#include "core/lyrics_result.h"
#include "core/monotonic_clock.h"
#include "core/status_event.h"
#include "core/track_info.h"
#include "notifications/notification_service.h"
#include "notifications/tray_status_sink.h"
#include "notifications/wallpaper_status_sink.h"
#include "state/lyrics_state_publisher.h"
#include "view/theme_loader.h"

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QtGlobal>

#include <memory>

namespace lw::classifier {
class ContentClassifier;
class MusicBrainzClient;
}  // namespace lw::classifier

namespace lw::core {
class IMediaSource;
class ManualOffsetProvider;
class PlaybackClock;
class SyncEngine;
}  // namespace lw::core

namespace lw::lyrics {
class CachingLyricsProvider;
class LrclibClient;
class ParallelAggregator;
}  // namespace lw::lyrics

namespace lw::audio {
class AudioRhythmSource;
}  // namespace lw::audio

namespace lw::platform {
class IAudioCapture;
class IAutostart;
class IDesktopIcons;
class IWallpaperHost;
}  // namespace lw::platform

namespace lw::state {
class InProcessStateSource;
class LocalSocketStateServer;
}  // namespace lw::state

namespace lw::view {
class LyricsViewModel;
}  // namespace lw::view

namespace lw::app {

class DesktopIconModel;
class DesktopView;
class MainWindow;
class ScreenWindow;
class SettingsPage;
class ShareWindow;
class StyleEditor;
class StylePreview;
class ThemeLibrary;
class LyricStyleModel;
class ThemeModel;
class TrayIcon;
class UpdateCheck;

// The composition root: the one place that creates every module and connects
// them to each other.
//
// Nothing else in the application knows what anything else is made of. A
// module is swapped by changing the line here that builds it, which is the
// point of every interface in the modules below.
//
// Reading it top to bottom is the quickest description of how the application
// works: what is playing goes to the clock and the engine, the track goes to
// the lyrics providers and the classifier, what comes back goes to the engine
// and the notifications, and all of it ends up in the state the view reads.
class Application : public QObject {
    Q_OBJECT

public:
    explicit Application(QObject* parent = nullptr);
    ~Application() override;

    // Builds everything and starts it. False means the application should
    // exit, which happens when another copy is already running.
    [[nodiscard]] bool start();

    [[nodiscard]] Settings& settings();

public slots:
    // The window at the screens, or as it is where it is open already.
    void openWindow();
    void showSettings();
    void showStyleEditor();

    // The one window, at whichever section was asked for.
    void showWindow(const QString& section);
    // Tells the wallpaper whether anyone can see it: the desktop showing,
    // and the form not open over it.
    void publishDesktopShown();
    void toggleLyricsVisible();
    void clearCache();

    // The page a newer version is to be had from, in the browser.
    void openNewVersion();
    void quit();

private:
    void buildMedia();
    void buildLyrics();

    // Hands the song's lyrics to the view, with or without the times of
    // their words as the user has it.
    void showLyrics();
    void buildNotifications();
    void buildView();
    void buildUpdates();
    void applySettings();
    void applyColorScheme();

    // Tells the settings window which players there are.
    void listPlayers();
    void buildFirstStyle();
    void applyStyle();

    // Opens or closes the audio device. Nothing is listened to unless the
    // look on screen has something bound to the music and there is music.
    void considerListening();

    // Puts a document on the desktop and in the preview without keeping it,
    // which is what the editor asks for while a control is being dragged.
    void showStyle(const style::StyleDocument& document);

    void refreshPreview();

    void onTrackChanged(const core::TrackInfo& track);
    void onLyricsReady(quint64 requestId, const core::LyricsResult& result);
    void onLookupFailed(quint64 requestId, const core::StatusEvent& status);
    void onClassified(quint64 requestId, classifier::ContentClass result);
    void onArtworkChanged(const QByteArray& imageData);

    // A picture of the album, from wherever it came, made the one shown.
    void showArtwork(const QByteArray& imageData);

    // Has the player's cover made large while there is somebody to see it.
    void considerEnlarging();
    void onSystemResumed();

    core::MonotonicClock m_clock;
    Settings m_settings;

    // The light or dark last asked for, so that it is only asked for once.
    QString m_colorScheme;
    SingleInstance m_instance;

    std::unique_ptr<core::IMediaSource> m_mediaSource;
    std::unique_ptr<core::PlaybackClock> m_playbackClock;
    std::unique_ptr<core::SyncEngine> m_engine;
    std::unique_ptr<core::ManualOffsetProvider> m_offset;

    std::unique_ptr<lyrics::LrclibClient> m_lrclib;
    std::unique_ptr<lyrics::ParallelAggregator> m_aggregator;
    std::unique_ptr<lyrics::CachingLyricsProvider> m_lyrics;

    std::unique_ptr<classifier::MusicBrainzClient> m_musicBrainz;
    std::unique_ptr<classifier::ContentClassifier> m_classifier;

    notifications::NotificationService m_notifications;
    notifications::TrayStatusSink m_traySink;
    notifications::WallpaperStatusSink m_wallpaperSink;

    state::LyricsStatePublisher m_publisher;
    std::unique_ptr<state::InProcessStateSource> m_stateSource;
    std::unique_ptr<state::LocalSocketStateServer> m_stateServer;

    // Heard only while something is bound to it. Built once, started and
    // stopped as the look and the music change.
    std::unique_ptr<platform::IAudioCapture> m_audioCapture;
    std::unique_ptr<audio::AudioRhythmSource> m_audioRhythm;

    view::ThemeLoader m_themeLoader;
    std::unique_ptr<view::LyricsViewModel> m_viewModel;
    std::unique_ptr<DesktopView> m_desktopView;
    std::unique_ptr<platform::IWallpaperHost> m_wallpaperHost;
    std::unique_ptr<platform::IAutostart> m_autostart;

    std::unique_ptr<TrayIcon> m_tray;
    std::unique_ptr<UpdateCheck> m_updates;
    std::unique_ptr<ScreenWindow> m_screens;
    std::unique_ptr<ShareWindow> m_share;

    // Built the first time the window is asked for. A window nobody opens
    // costs nothing until they do.
    std::unique_ptr<StyleEditor> m_styleEditor;
    std::unique_ptr<StylePreview> m_stylePreview;
    std::unique_ptr<ThemeLibrary> m_themeLibrary;
    std::unique_ptr<ThemeModel> m_themes;
    std::unique_ptr<LyricStyleModel> m_lyricStyles;
    std::unique_ptr<LyricStyleModel> m_cardStyles;
    std::unique_ptr<SettingsPage> m_settingsPage;
    std::unique_ptr<platform::IDesktopIcons> m_desktopIcons;
    std::unique_ptr<DesktopIconModel> m_iconModel;
    std::unique_ptr<MainWindow> m_window;

    // Every lookup carries an id, so an answer for a song that is no longer
    // playing is recognised as stale and dropped.
    quint64 m_nextRequestId = 1;
    quint64 m_currentRequestId = 0;

    // The colour borrowed from the album art of what is playing, or empty.
    // Kept so that opening the editor can show it in the preview.
    QString m_accentColor;

    // Where the album art is written so that a view in another process can
    // open it. Made when the first picture arrives.
    std::unique_ptr<ArtworkFile> m_artwork;

    // The album art as the player gave it, and what makes a large one of it.
    QByteArray m_playerCover;
    artwork::CoverEnlarger m_enlarger;
};

}  // namespace lw::app
