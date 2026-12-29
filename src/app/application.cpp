#include "app/application.h"

#include "app/desktop_icon_model.h"
#include "app/desktop_view.h"
#include "app/logging.h"
#include "app/lyric_style_model.h"
#include "app/main_window.h"
#include "app/screen_window.h"
#include "app/settings_page.h"
#include "app/share_window.h"
#include "app/style_editor.h"
#include "app/style_preview.h"
#include "app/theme_library.h"
#include "app/theme_model.h"
#include "app/tray_icon.h"
#include "app/tray_notification_sink.h"
#include "app/update_check.h"
#include "audio/audio_rhythm_source.h"
#include "classifier/content_classifier.h"
#include "classifier/musicbrainz_client.h"
#include "core/composite_offset_provider.h"
#include "core/i_media_source.h"
#include "core/manual_offset_provider.h"
#include "core/playback_clock.h"
#include "core/sync_engine.h"
#include "lyrics/caching_lyrics_provider.h"
#include "lyrics/lrclib_client.h"
#include "lyrics/parallel_aggregator.h"
#include "notifications/status_notices.h"
#include "platform/i_audio_capture.h"
#include "platform/i_autostart.h"
#include "platform/i_desktop_icons.h"
#include "platform/i_global_hotkey.h"
#include "platform/i_wallpaper_host.h"
#include "platform/media_source_factory.h"
#include "platform/wallpaper_host_factory.h"
#include "state/in_process_state_source.h"
#include "state/local_socket_state_server.h"
#include "style/album_accent.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "style/style_migration.h"
#include "view/lyrics_view_model.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QGuiApplication>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QScreen>
#include <QStandardPaths>
#include <QStyleHints>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logApp, "lw.app")

[[nodiscard]] QString cachePath() {
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(directory).filePath(QStringLiteral("lyrics-cache.sqlite"));
}

}  // namespace

Application::Application(QObject* parent) : QObject(parent) {}

Application::~Application() = default;

Settings& Application::settings() {
    return m_settings;
}

bool Application::start() {
    // One copy only. A second launch opens the settings of the one already
    // running rather than adding another set of lyrics to the desktop.
    if (!m_instance.claim(SingleInstance::defaultName())) {
        qCInfo(logApp) << "another copy is already running";
        return false;
    }
    connect(&m_instance, &SingleInstance::secondInstanceStarted, this, &Application::openWindow);
    connect(&m_instance, &SingleInstance::quitRequested, this, &Application::quit);

    m_settings.load(Settings::defaultPath());
    connect(&m_settings, &Settings::changed, this, &Application::applySettings);

    m_autostart = platform::createAutostart();

    buildMedia();
    buildLyrics();
    buildNotifications();
    buildView();
    buildUpdates();

    // After the view, because the wallpaper host is what knows how much room
    // the desktop icons need.
    if (!m_settings.hasStyle()) {
        buildFirstStyle();
    }

    applySettings();

    if (m_mediaSource) {
        m_mediaSource->start();
    } else {
        qCWarning(logApp) << "no media source on this platform; nothing will be detected";
    }

    return true;
}

void Application::buildMedia() {
    m_mediaSource = platform::createMediaSource(m_clock);
    m_playbackClock = std::make_unique<core::PlaybackClock>(m_clock);
    m_engine = std::make_unique<core::SyncEngine>(*m_playbackClock);
    m_offset = std::make_unique<core::ManualOffsetProvider>();

    m_engine->setOffsetProvider(m_offset.get());

    if (m_mediaSource) {
        connect(m_mediaSource.get(),
                &core::IMediaSource::playbackStateChanged,
                this,
                [this](core::PlaybackState state) {
                    m_playbackClock->setPlaybackState(state);
                    m_publisher.setPositionMs(m_playbackClock->positionMs());
                    m_publisher.setPlaybackState(state);

                    // Nothing to hear while nothing is playing.
                    considerListening();
                });

        connect(m_mediaSource.get(),
                &core::IMediaSource::positionUpdated,
                this,
                [this](qint64 positionMs, qint64 sampledAtMs) {
                    m_playbackClock->applySample(positionMs, sampledAtMs);

                    // A view drawing a line as it is sung needs to know
                    // where the song is. It is told when the position jumps
                    // rather than as it runs, which is what a sample is.
                    m_publisher.setPositionMs(m_playbackClock->positionMs());
                });

        connect(m_mediaSource.get(),
                &core::IMediaSource::trackChanged,
                this,
                &Application::onTrackChanged);

        // The art is not cleared when the track changes. It arrives from the
        // same read of the metadata that the track does and often reaches
        // here first, because the track is debounced and it is not; clearing
        // on the track would throw away the colour that had just arrived.
        // A source says there is no art by sending none, which both of them
        // do for every track.
        connect(m_mediaSource.get(),
                &core::IMediaSource::artworkChanged,
                this,
                &Application::onArtworkChanged);

        connect(m_mediaSource.get(), &core::IMediaSource::playersChanged, this, &Application::listPlayers);
    }

    connect(&m_enlarger,
            &artwork::CoverEnlarger::ready,
            this,
            [this](const QByteArray& cover, const QByteArray& large) {
                if (cover == m_playerCover) {
                    showArtwork(large);
                }
            });

    connect(m_engine.get(), &core::SyncEngine::activeLineChanged, this, [this](int index) {
        // The position first, so that a view reading both sees where the
        // song is before it hears which line that makes current.
        m_publisher.setPositionMs(m_playbackClock->positionMs());
        m_publisher.setActiveLineIndex(index);
    });

    connect(m_engine.get(),
            &core::SyncEngine::lyricsReady,
            this,
            [this] { showLyrics(); });

    m_publisher.setAheadMs(m_engine->aheadMs());
    connect(m_engine.get(), &core::SyncEngine::aheadChanged, this, [this](qint64 aheadMs) {
        m_publisher.setAheadMs(aheadMs);
    });

    connect(m_engine.get(), &core::SyncEngine::lyricsUnavailable, this, [this] {
        m_publisher.setLyrics(core::LyricsDocument{});
    });
}

void Application::showLyrics() {
    const core::LyricsDocument& document = m_engine->document();
    m_publisher.setLyrics(m_settings.wordByWord() ? document : document.withoutWordTimes());
}

void Application::buildLyrics() {
    m_lrclib = std::make_unique<lyrics::LrclibClient>();

    // The one source there is today. Another joins it here: all of them are
    // asked at once and the best answer wins, and the order they are added in
    // settles two equally good answers.
    m_aggregator = std::make_unique<lyrics::ParallelAggregator>();
    m_aggregator->addSource(m_lrclib.get());

    // The cache wraps the sources rather than sitting among them: only a
    // wrapper can both answer a lookup before it is made and record what
    // came back.
    m_lyrics = std::make_unique<lyrics::CachingLyricsProvider>(*m_aggregator, cachePath());

    connect(m_lyrics.get(), &core::ILyricsProvider::resultReady, this, &Application::onLyricsReady);
    connect(
        m_lyrics.get(), &core::ILyricsProvider::requestFailed, this, &Application::onLookupFailed);

    m_musicBrainz = std::make_unique<classifier::MusicBrainzClient>(m_clock);
    m_classifier = std::make_unique<classifier::ContentClassifier>();
    m_classifier->setMusicLookup(m_musicBrainz.get());

    connect(m_classifier.get(),
            &classifier::ContentClassifier::classified,
            this,
            &Application::onClassified);
}

void Application::buildNotifications() {
    m_notifications.addSink(&m_traySink);
    m_notifications.addSink(&m_wallpaperSink);

    connect(&m_notifications,
            &notifications::NotificationService::artistMuted,
            this,
            [this](const QString& artist) { m_settings.muteArtist(artist); });

    // The wallpaper sink holds text; the stream carries it to whatever is
    // drawing, here or in another process.
    connect(
        &m_wallpaperSink,
        &notifications::WallpaperStatusSink::transientMessageChanged,
        this,
        [this](const QString& message) { m_publisher.setStatus(message, m_wallpaperSink.tags()); });
    connect(&m_wallpaperSink,
            &notifications::WallpaperStatusSink::tagsChanged,
            this,
            [this](const QStringList& tags) {
                m_publisher.setStatus(m_wallpaperSink.transientMessage(), tags);
            });
}

void Application::buildView() {
    m_stateSource = std::make_unique<state::InProcessStateSource>(m_publisher);
    m_viewModel = std::make_unique<view::LyricsViewModel>(*m_stateSource);

    // What the scene follows when something in it is bound to the music.
    // Built now and listening to nothing: the device is opened only when
    // there is a reason, which is a look that reacts and music playing.
    m_audioRhythm = std::make_unique<audio::AudioRhythmSource>();
    m_audioCapture = platform::createAudioCapture();

    if (m_audioCapture) {
        connect(m_audioCapture.get(),
                &platform::IAudioCapture::samplesReady,
                m_audioRhythm.get(),
                &audio::AudioRhythmSource::takeSamples);

        connect(m_audioCapture.get(),
                &platform::IAudioCapture::deviceChanged,
                this,
                [](const QString& name) { qCInfo(logApp) << "following the sound of" << name; });
    }

    m_viewModel->setRhythmSource(m_audioRhythm.get());

    // Served on a socket as well, for a view that runs in the desktop shell
    // rather than here. Costing nothing when nobody connects is what makes it
    // reasonable to always offer.
    m_stateServer = std::make_unique<state::LocalSocketStateServer>(m_publisher);
    if (!m_stateServer->listen(state::LocalSocketStateServer::defaultSocketName())) {
        qCWarning(logApp) << "the state is not being served; a wallpaper plugin cannot connect";
    }

    m_wallpaperHost = platform::createWallpaperHost();

    m_tray = std::make_unique<TrayIcon>();
    if (!m_tray->show()) {
        qCWarning(logApp) << "no tray icon, so the menu cannot be reached";
    }

    // The screens, and the key that opens them. The wallpaper rests while one
    // is on, and the music is listened to whatever the wallpaper shows.
    m_screens = std::make_unique<ScreenWindow>(
        *m_viewModel, m_settings, platform::createGlobalHotkey(), this);
    connect(m_screens.get(), &ScreenWindow::openChanged, this, [this] {
        publishDesktopShown();
        considerListening();
    });
    const auto nameTheKey = [this] {
        m_tray->setScreenKey(m_screens->keyWorks() ? m_settings.screenKey() : QString{});
    };
    connect(m_screens.get(), &ScreenWindow::keyWorksChanged, this, nameTheKey);
    nameTheKey();
    connect(m_tray.get(), &TrayIcon::screenRequested, m_screens.get(), &ScreenWindow::show);

    // The window a picture of the song is made in, and its key. What is behind
    // the lyrics on the desktop is behind them in the picture as well.
    m_share = std::make_unique<ShareWindow>(
        m_publisher, m_settings, platform::createGlobalHotkey(), this);
    connect(m_share.get(), &ShareWindow::openChanged, this, &Application::considerEnlarging);
    connect(m_screens.get(), &ScreenWindow::openChanged, this, [this] {
        m_share->setFullScreen(m_screens->isOpen());
    });
    const auto nameTheShareKey = [this] {
        m_tray->setShareKey(m_share->keyWorks() ? m_settings.shareKey() : QString{});
    };
    connect(m_share.get(), &ShareWindow::keyWorksChanged, this, nameTheShareKey);
    nameTheShareKey();
    connect(m_tray.get(), &TrayIcon::shareRequested, m_share.get(), &ShareWindow::show);
    const auto tellTheGround = [this] {
        m_share->setGround(m_viewModel->wallpaperUrl(), m_viewModel->desktopColor());
    };
    connect(m_viewModel.get(), &view::LyricsViewModel::wallpaperUrlChanged, this, tellTheGround);
    connect(m_viewModel.get(), &view::LyricsViewModel::desktopColorChanged, this, tellTheGround);

    connect(m_tray.get(), &TrayIcon::windowRequested, this, &Application::openWindow);
    connect(m_tray.get(), &TrayIcon::settingsRequested, this, &Application::showSettings);
    connect(m_tray.get(), &TrayIcon::styleEditorRequested, this, &Application::showStyleEditor);
    connect(
        m_tray.get(), &TrayIcon::toggleLyricsRequested, this, &Application::toggleLyricsVisible);
    connect(m_tray.get(), &TrayIcon::quitRequested, this, &Application::quit);

    connect(&m_traySink,
            &notifications::TrayStatusSink::tooltipChanged,
            this,
            [this](const QString& tooltip) { m_tray->setTooltip(tooltip); });

    // The sink the notification service has been routing to since it was
    // written. Everything about when to show one is already decided by then.
    m_notifications.addSink(new TrayNotificationSink(*m_tray, this));

    m_desktopView = std::make_unique<DesktopView>(*m_viewModel, m_wallpaperHost.get(), this);

    QString reason;
    if (!m_desktopView->show(reason)) {
        // On KDE this is expected: the view there is a plugin the shell
        // loads, and the first run explains how to choose it.
        qCInfo(logApp) << "the lyrics are not on a window here:" << reason;
    }

    if (m_wallpaperHost) {
        connect(m_wallpaperHost.get(),
                &platform::IWallpaperHost::systemResumed,
                this,
                &Application::onSystemResumed);

        publishDesktopShown();
        connect(m_wallpaperHost.get(),
                &platform::IWallpaperHost::desktopVisibleChanged,
                this,
                [this](bool) {
                    publishDesktopShown();

                    // Something covering the desktop is something covering
                    // the scene, and nothing behind it needs drawing. Nor
                    // hearing, where it has the whole screen.
                    considerListening();
                });

        // The editor's preview draws the user's own wallpaper, so it follows
        // the same things the desktop does.
        connect(m_viewModel.get(),
                &view::LyricsViewModel::availableAreaChanged,
                this,
                &Application::refreshPreview);
        connect(m_wallpaperHost.get(),
                &platform::IWallpaperHost::wallpaperChanged,
                this,
                &Application::refreshPreview);
        connect(m_wallpaperHost.get(),
                &platform::IWallpaperHost::targetGeometryChanged,
                this,
                &Application::refreshPreview);
    }
}

void Application::buildUpdates() {
    m_updates = std::make_unique<UpdateCheck>();
    connect(m_updates.get(), &UpdateCheck::newVersionFound, this, [this](const QString& version) {
        m_tray->setNewVersion(version, m_settings.announcedVersion() != version);
        m_settings.setAnnouncedVersion(version);
        if (m_settingsPage) {
            m_settingsPage->setNewVersion(version);
        }
    });
    connect(m_tray.get(), &TrayIcon::newVersionRequested, this, &Application::openNewVersion);
}

void Application::openNewVersion() {
    QDesktopServices::openUrl(m_updates->page());
}

void Application::listPlayers() {
    // Nobody to tell until the window has been opened once.
    if (m_settingsPage && m_mediaSource) {
        m_settingsPage->setPlayers(m_mediaSource->players(), m_mediaSource->followedPlayer());
    }
}

void Application::applyColorScheme() {
    const QString mode = m_settings.editorMode();
    if (m_colorScheme == mode) {
        return;
    }
    m_colorScheme = mode;

    // The title bar, the tray's menu and the colour picker are the desktop's
    // to draw, and are to match the window. Left alone, they and the window
    // are whatever the desktop is, and change when it does.
    QStyleHints* hints = QGuiApplication::styleHints();
    if (mode == QLatin1String("light")) {
        hints->setColorScheme(Qt::ColorScheme::Light);
    } else if (mode == QLatin1String("dark")) {
        hints->setColorScheme(Qt::ColorScheme::Dark);
    } else {
        hints->unsetColorScheme();
    }
}

void Application::applySettings() {
    applyColorScheme();
    m_offset->setOffsetMs(m_settings.manualOffsetMs());

    showLyrics();
    if (m_stylePreview) {
        m_stylePreview->setWordByWord(m_settings.wordByWord());
    }

    if (m_mediaSource) {
        m_mediaSource->setIgnoredPlayers(m_settings.ignoredPlayers().keys());
    }

    if (m_updates) {
        m_updates->setEnabled(m_settings.checkForUpdates());
    }

    if (m_wallpaperHost) {
        m_wallpaperHost->setPausesBehindWindows(m_settings.pauseBehindWindows());
    }

    m_notifications.setAlertsEnabled(m_settings.notificationsEnabled());
    m_notifications.setMutedArtists(m_settings.mutedArtists());

    m_publisher.setLyricsVisible(m_settings.lyricsVisible());
    if (m_tray) {
        m_tray->setLyricsVisible(m_settings.lyricsVisible());
    }

    if (m_autostart && m_autostart->isEnabled() != m_settings.startOnLogin()) {
        if (!m_autostart->setEnabled(m_settings.startOnLogin())) {
            qCWarning(logApp) << "could not change the login entry at" << m_autostart->describe();
        }
    }

    // The screen the lyrics go on, the primary one unless the user said
    // otherwise.
    if (m_desktopView) {
        QScreen* chosen = nullptr;
        if (!m_settings.screenName().isEmpty()) {
            const QList<QScreen*> screens = QGuiApplication::screens();
            for (QScreen* screen : screens) {
                if (screen->name() == m_settings.screenName()) {
                    chosen = screen;
                    break;
                }
            }
        }
        m_desktopView->setScreen(chosen);
        if (m_screens) {
            m_screens->setScreen(chosen);
        }
        if (m_share) {
            m_share->setScreen(chosen);
        }
    }

    applyStyle();

    // Written as it changes rather than on exit, so a crash or a power cut
    // does not lose what the user just chose.
    const bool saved = m_settings.save();
    Q_UNUSED(saved)
}

// The first document, for a first run or for settings written before the
// style editor existed. This is the only place that can build it: the theme
// the user had chosen is a file, and the loader that finds it lives here.
void Application::buildFirstStyle() {
    const QString name = m_settings.themeName().isEmpty()
                             ? QString::fromUtf8(view::ThemeLoader::kDefaultThemeName)
                             : m_settings.themeName();

    QStringList problems;
    style::StyleDocument document =
        style::readStyleOrLegacy(m_themeLoader.loadByName(name), &problems);
    for (const QString& problem : problems) {
        qCInfo(logApp) << "theme" << name << ":" << problem;
    }

    // Whatever the user had adjusted on top of that theme in the old settings
    // window, so that their text size and alignment survive the move.
    style::applyLegacyAppearance(document, m_settings.legacyAppearance());

    m_settings.setStyle(document);
}

void Application::applyStyle() {
    showStyle(m_settings.style());

    // A look with nothing bound to the music needs no microphone of any
    // kind opened for it, and most looks are that.
    considerListening();
}

// Whether to open the audio device at all.
//
// The rule is the one the eye would use: there has to be something on
// screen that moves to the music, music playing, and somebody able to see
// it. Anything else and the device is closed, which is also what stops the
// scene drawing: with nothing listening, every reaction lets go and the
// scene settles.
void Application::considerListening() {
    const bool playing = m_playbackClock != nullptr &&
                         m_playbackClock->playbackState() == core::PlaybackState::Playing;
    if (m_screens) {
        m_screens->setPlaying(playing);
    }

    if (!m_audioCapture) {
        return;
    }

    const bool reacts = m_settings.style().followsTheMusic();

    // Behind a window somebody works in it goes on listening: beginning again
    // takes up to a second, and the bars would stand still on every return.
    const bool onScreen = m_settings.lyricsVisible() &&
                          (m_wallpaperHost == nullptr || !m_wallpaperHost->isScreenTaken());

    // Every one of the full screens moves with the music.
    const bool fullScreen = m_screens != nullptr && m_screens->isOpen();

    const bool wanted = playing && ((reacts && onScreen) || fullScreen);
    if (wanted == m_audioCapture->isCapturing()) {
        return;
    }

    if (wanted) {
        qCInfo(logApp) << "listening to the music: something on screen moves with it";
        m_audioCapture->start();
        return;
    }

    qCInfo(logApp) << "not listening any more";
    m_audioCapture->stop();
    m_audioRhythm->silence();
}

void Application::showStyle(const style::StyleDocument& document) {
    const style::StyleDocument& shown = document;

    // How eager the listening is about swells and drops is a thing the look
    // asks for, and the listening is upstream of every look, so it is told
    // here. The first layer that asks wins: there is one pair of ears.
    for (const style::StyleLayer& layer : shown.layers()) {
        const QVariantMap values = shown.resolved(layer.id);
        if (!values.contains(QStringLiteral("dropSensitivity"))) {
            continue;
        }

        audio::MusicStateSettings listening;
        listening.buildUpSensitivity =
            values.value(QStringLiteral("buildUpSensitivity"), 1.0).toDouble();
        listening.dropSensitivity = values.value(QStringLiteral("dropSensitivity"), 1.0).toDouble();

        if (m_audioRhythm) {
            m_audioRhythm->setMusicStateSettings(listening);
        }
        break;
    }

    const QJsonObject asData = shown.toJson();
    m_publisher.setStyle(asData);

    // The preview draws exactly what the desktop draws, so that what is
    // being judged in the editor is the thing itself.
    if (m_stylePreview) {
        m_stylePreview->setStyle(asData);
    }
}

void Application::refreshPreview() {
    if (!m_stylePreview || !m_wallpaperHost) {
        return;
    }

    m_stylePreview->setWallpaper(m_wallpaperHost->wallpaperImageUrl(),
                                 m_wallpaperHost->desktopColor());
    m_stylePreview->setScreenSize(m_wallpaperHost->targetGeometry().size());
    m_stylePreview->lyrics()->setAvailableArea(m_viewModel->availableArea());
}

void Application::onTrackChanged(const core::TrackInfo& track) {
    if (m_currentRequestId != 0) {
        m_lyrics->cancel(m_currentRequestId);
        m_classifier->cancel(m_currentRequestId);
    }

    // The estimate kept from the previous song means nothing for this one.
    m_playbackClock->reset();
    m_engine->setTrack(track);
    m_notifications.setCurrentTrack(track);
    m_publisher.beginTrack(track);
    m_traySink.trackChanged(track);

    if (track.isEmpty()) {
        m_currentRequestId = 0;
        m_engine->clearLyrics();
        return;
    }

    m_currentRequestId = m_nextRequestId++;

    // Both run at once. Whether this is music decides only whether the user
    // is told that nothing was found, so it never holds the lookup up.
    m_classifier->classify(m_currentRequestId, track);
    m_lyrics->request(m_currentRequestId, track);
}

void Application::onLyricsReady(quint64 requestId, const core::LyricsResult& result) {
    if (requestId != m_currentRequestId) {
        return;  // an answer for a song that is no longer playing
    }

    m_engine->setLyrics(result);

    if (const auto status = notifications::statusForResult(m_engine->track(), result)) {
        m_notifications.report(*status);
    }
}

void Application::onLookupFailed(quint64 requestId, const core::StatusEvent& status) {
    if (requestId != m_currentRequestId) {
        return;
    }

    m_engine->clearLyrics();
    m_notifications.report(status);
}

void Application::onClassified(quint64 requestId, classifier::ContentClass result) {
    if (requestId != m_currentRequestId) {
        return;
    }

    m_notifications.setContentClass(result);
}

void Application::onArtworkChanged(const QByteArray& imageData) {
    m_playerCover = imageData;

    // The player's own at once, and the large one in its place as soon as it
    // is made. One made before is there from the start.
    const QByteArray large = m_enlarger.made(imageData);
    showArtwork(large.isEmpty() ? imageData : large);

    if (large.isEmpty()) {
        considerEnlarging();
    }
}

void Application::considerEnlarging() {
    if (m_playerCover.isEmpty()) {
        m_enlarger.stop();
        return;
    }

    // Behind a game or a film nobody sees the cover, and the processor is
    // wanted elsewhere: it is made when there is somebody to see it. Behind any
    // other window it is made at once, to be there when the desktop is.
    const bool desktop = m_wallpaperHost == nullptr || !m_wallpaperHost->isScreenTaken();
    const bool windowOpen = m_window != nullptr && m_window->isOpen();
    const bool fullScreen = m_screens != nullptr && m_screens->isOpen();
    const bool sharing = m_share != nullptr && m_share->isOpen();
    if (desktop || windowOpen || fullScreen || sharing) {
        m_enlarger.enlarge(m_playerCover);
    } else {
        m_enlarger.stop();
    }
}

void Application::showArtwork(const QByteArray& imageData) {
    // The picture itself, where a view can open it. The view may be in
    // another process, so what travels is the path.
    if (!m_artwork) {
        m_artwork = std::make_unique<ArtworkFile>(
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    }

    m_publisher.setArtworkPath(m_artwork->put(imageData));

    const QColor accent = style::accentFromArtwork(imageData);
    const QString borrowed = accent.isValid() ? accent.name() : QString{};

    if (borrowed != m_accentColor) {
        // Worth a line: a style set to take its colour from the album art
        // looks broken when there is no art, and this is the difference
        // between no art, art nothing could be taken from, and a colour.
        qCInfo(logApp) << "album art:" << imageData.size() << "bytes, colour"
                       << (borrowed.isEmpty() ? QStringLiteral("none") : borrowed);
    }

    m_accentColor = borrowed;

    m_publisher.setAccentColor(m_accentColor);
    if (m_stylePreview) {
        m_stylePreview->setAccentColor(m_accentColor);
    }
}

void Application::onSystemResumed() {
    // The machine has been asleep. Whatever the clock thought the position
    // was is meaningless now, and the player will say where it really is.
    qCInfo(logApp) << "resumed from sleep; starting the position again";
    m_playbackClock->reset();
}

void Application::openWindow() {
    const bool open = m_window != nullptr && m_window->isVisible();
    showWindow(open ? QString{} : QString::fromUtf8(MainWindow::kScreens));
}

void Application::showSettings() {
    showWindow(QString::fromUtf8(MainWindow::kSettings));
}

void Application::showStyleEditor() {
    showWindow(QString::fromUtf8(MainWindow::kThemes));
}

void Application::showWindow(const QString& section) {
    if (!m_styleEditor) {
        m_styleEditor = std::make_unique<StyleEditor>();
        m_stylePreview = std::make_unique<StylePreview>();
        m_stylePreview->setWordByWord(m_settings.wordByWord());

        // The themes are files, and this is the only place that knows where
        // the user's files go.
        m_themeLibrary =
            std::make_unique<ThemeLibrary>(m_themeLoader, view::ThemeLoader::userDirectory());
        m_themes = std::make_unique<ThemeModel>(*m_themeLibrary);

        // The ways the words themselves can be shown. The cards are live
        // views like the theme cards, so they follow the same invented beat.
        m_lyricStyles = std::make_unique<LyricStyleModel>();
        m_lyricStyles->setRhythmSource(m_stylePreview->rhythm());

        // And the cards the words can sit in, which are chosen the same way.
        m_cardStyles = std::make_unique<LyricStyleModel>(QStringLiteral("cardStyle"));
        m_cardStyles->setRhythmSource(m_stylePreview->rhythm());

        // A card is the real view drawing that theme, so a theme that moves
        // with the music moves on its card too: the same invented beat the
        // big preview runs on.
        m_themes->setRhythmSource(m_stylePreview->rhythm());

        // Two signals, because an edit halfway through a drag is worth
        // showing and not worth keeping.
        connect(m_styleEditor.get(), &StyleEditor::previewRequested, this, &Application::showStyle);
        connect(m_styleEditor.get(),
                &StyleEditor::committed,
                this,
                [this](const style::StyleDocument& document) {
                    m_settings.setStyle(document);
                    m_settings.setKeptStyles(m_styleEditor->kept());

                    // Which saved theme the look came from, kept in step so
                    // that the two never disagree about what it is called.
                    m_settings.setThemeName(document.name());
                });

        // Choosing a card is an edit, and the model has never heard of the
        // history that makes it one.
        connect(m_themes.get(), &ThemeModel::chosen, m_styleEditor.get(), &StyleEditor::applyTheme);
        connect(m_themes.get(), &ThemeModel::taken, m_styleEditor.get(), &StyleEditor::takeTheme);

        // A card shows what choosing it gives: that style with its own
        // settings, not with the ones of the style in use.
        for (LyricStyleModel* model : {m_lyricStyles.get(), m_cardStyles.get()}) {
            model->setChooser([this](const QString& key, const QString& id) {
                return m_styleEditor->documentWith(key, id);
            });
        }
        connect(m_styleEditor.get(), &StyleEditor::documentChanged, this, [this] {
            m_themes->setCurrentDocument(m_styleEditor->document());

            // Every style card draws the look being edited, so an edit
            // anywhere shows up on all of them.
            m_lyricStyles->setCurrentDocument(m_styleEditor->document());
            m_cardStyles->setCurrentDocument(m_styleEditor->document());
        });

        // The icons of the real desktop, so that somebody placing their
        // words can see what they are placing them around. Read when the
        // window opens rather than watched: the shell has no way to say
        // that an icon was dragged.
        m_iconModel = std::make_unique<DesktopIconModel>();
        m_desktopIcons = platform::createDesktopIcons();
        if (m_desktopIcons) {
            const auto drawTheIcons = [this] {
                const QScreen* screen = QGuiApplication::primaryScreen();
                m_iconModel->setIcons(m_desktopIcons->icons(),
                                      screen != nullptr ? screen->devicePixelRatio() : 1.0);
            };
            connect(m_desktopIcons.get(), &platform::IDesktopIcons::changed, this, drawTheIcons);
            if (m_wallpaperHost) {
                connect(m_wallpaperHost.get(),
                        &platform::IWallpaperHost::targetGeometryChanged,
                        this,
                        drawTheIcons);
            }

            // Coming back to a section that draws them is as good a moment
            // as any to ask again.
            connect(m_stylePreview.get(), &StylePreview::runningChanged, this, [this] {
                if (m_stylePreview->isRunning()) {
                    m_desktopIcons->refresh();
                }
            });
        }

        // The settings live in the same window, so what they need from the
        // machine is built with it.
        m_settingsPage = std::make_unique<SettingsPage>(m_settings, m_autostart.get());
        connect(m_settingsPage.get(),
                &SettingsPage::clearCacheRequested,
                this,
                &Application::clearCache);
        connect(m_settingsPage.get(),
                &SettingsPage::newVersionRequested,
                this,
                &Application::openNewVersion);
        m_settingsPage->setNewVersion(m_updates->newVersion());
        listPlayers();

        m_window = std::make_unique<MainWindow>(*m_styleEditor,
                                                *m_stylePreview,
                                                *m_themes,
                                                *m_lyricStyles,
                                                *m_cardStyles,
                                                m_settings,
                                                *m_settingsPage,
                                                *m_iconModel,
                                                *m_screens,
                                                *m_share,
                                                this);

        // The wallpaper rests while the form is open: the preview shows the
        // same thing, and drawing it twice is what made the form slow.
        connect(m_window.get(), &MainWindow::openChanged, this, [this] { publishDesktopShown(); });
    }

    // Whatever the application is using now is where the editing starts, and
    // the history starts there with it.
    m_styleEditor->setKept(m_settings.keptStyles());
    m_styleEditor->setDocument(m_settings.style());

    // Read again every time: a theme file may have been copied in since the
    // editor was last open.
    m_themes->refresh();

    refreshPreview();
    m_stylePreview->setAccentColor(m_accentColor);

    if (m_desktopIcons) {
        m_desktopIcons->refresh();
    }
    showStyle(m_settings.style());

    m_window->show(section);
}

void Application::publishDesktopShown() {
    const bool desktop = m_wallpaperHost == nullptr || m_wallpaperHost->isDesktopVisible();
    const bool formOpen = m_window != nullptr && m_window->isOpen();
    const bool fullScreen = m_screens != nullptr && m_screens->isOpen();
    m_publisher.setDesktopVisible(desktop && !formOpen && !fullScreen);

    // Seen again, perhaps, with a cover still small.
    considerEnlarging();
}

void Application::toggleLyricsVisible() {
    m_settings.setLyricsVisible(!m_settings.lyricsVisible());
}

void Application::clearCache() {
    qCInfo(logApp) << "emptying the lyrics cache";
    m_lyrics->clearCache();
}

void Application::quit() {
    const bool saved = m_settings.save();
    Q_UNUSED(saved)

    if (m_mediaSource) {
        m_mediaSource->stop();
    }

    QCoreApplication::quit();
}

}  // namespace lw::app
