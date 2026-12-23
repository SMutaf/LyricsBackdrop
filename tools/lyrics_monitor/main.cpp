// Debug tool: runs the whole pipeline and prints the current lyric line.
//
// It wires a media source to the playback clock, the sync engine and the
// lyrics providers, exactly as the application will, and writes each line to
// the console as it becomes current. That makes everything up to the view
// verifiable before any view exists.

#include "classifier/content_class.h"
#include "classifier/content_classifier.h"
#include "classifier/musicbrainz_client.h"
#include "core/enums.h"
#include "core/i_media_source.h"
#include "core/lyrics_document.h"
#include "core/lyrics_result.h"
#include "core/monotonic_clock.h"
#include "core/playback_clock.h"
#include "core/status_event.h"
#include "core/sync_engine.h"
#include "core/track_info.h"
#include "lyrics/caching_lyrics_provider.h"
#include "lyrics/lrclib_client.h"
#include "lyrics/parallel_aggregator.h"
#include "notifications/i_status_sink.h"
#include "notifications/notice.h"
#include "notifications/notification_service.h"
#include "notifications/status_notices.h"
#include "notifications/tray_status_sink.h"
#include "notifications/wallpaper_status_sink.h"
#include "platform/media_source_factory.h"
#include "state/local_socket_state_server.h"
#include "state/lyrics_state_publisher.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QLoggingCategory>
#include <QMetaEnum>
#include <QObject>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QtGlobal>

#include <memory>

namespace {

QTextStream& out() {
    static QTextStream stream(stdout);
    return stream;
}

void writeLine(qint64 atMs, const QString& label, const QString& text) {
    out() << QStringLiteral("[%1 ms] %2  %3").arg(atMs, 9).arg(label, -9).arg(text) << Qt::endl;
}

QString describe(lw::classifier::ContentClass result) {
    return QString::fromUtf8(
        QMetaEnum::fromType<lw::classifier::ContentClass>().valueToKey(static_cast<int>(result)));
}

QString describe(const lw::core::TrackInfo& track) {
    if (track.isEmpty()) {
        return QStringLiteral("(nothing playing)");
    }
    return QStringLiteral("\"%1\" by \"%2\" (%3 ms, %4)")
        .arg(track.title, track.artist)
        .arg(track.durationMs)
        .arg(track.sourceApp);
}

QString defaultCachePath() {
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(directory).filePath(QStringLiteral("lyrics-cache.sqlite"));
}

// Shows that a new way of presenting a status is just another sink: this one
// prints what a desktop notification would have interrupted the user with.
// No Q_OBJECT is needed because it declares nothing of its own.
class ConsoleAlertSink final : public lw::notifications::IStatusSink {
public:
    [[nodiscard]] lw::notifications::NoticeChannel channel() const override {
        return lw::notifications::NoticeChannel::Alert;
    }

    void present(const lw::notifications::Notice& notice) override {
        QString actions;
        if (notice.offersManualSearch) {
            actions = QStringLiteral("  [Search manually] [Don't notify for this artist]");
        }
        out() << QStringLiteral("            ALERT      %1%2").arg(notice.text, actions)
              << Qt::endl;
    }

    void trackChanged(const lw::core::TrackInfo& track) override {
        Q_UNUSED(track)
    }
};

}  // namespace

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("lyrics-wallpaper"));
    QCoreApplication::setApplicationName(QStringLiteral("lyrics-wallpaper"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LW_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Follows what is playing, fetches its lyrics and prints the current "
                       "line as it changes."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption playerOption(
        QStringList{QStringLiteral("p"), QStringLiteral("player")},
        QStringLiteral("Follow only this player: an MPRIS bus name on Linux, the id of its "
                       "application on Windows, such as Spotify.exe."),
        QStringLiteral("name"));
    const QCommandLineOption cacheOption(
        QStringLiteral("cache"),
        QStringLiteral("Cache database to use. Defaults to the application data directory; "
                       "pass :memory: for a cache that is thrown away on exit."),
        QStringLiteral("path"),
        defaultCachePath());
    const QCommandLineOption noCacheOption(
        QStringLiteral("no-cache"),
        QStringLiteral("Ask the service every time, bypassing the cache entirely."));
    const QCommandLineOption publishOption(
        QStringLiteral("publish"),
        QStringLiteral("Also serve the state on a local socket, which is how a view in another "
                       "process receives it. Defaults to the name the view looks for."),
        QStringLiteral("socket"),
        lw::state::LocalSocketStateServer::defaultSocketName());
    const QCommandLineOption noMusicBrainzOption(
        QStringLiteral("no-musicbrainz"),
        QStringLiteral("Do not consult MusicBrainz about tracks the classification rules "
                       "cannot settle; they stay Uncertain."));
    // No short form: -v is taken by the version option Qt adds.
    const QCommandLineOption verboseOption(
        QStringLiteral("verbose"),
        QStringLiteral("Also print the diagnostics of the media source and the lyrics "
                       "providers, including every request made."));

    parser.addOption(playerOption);
    parser.addOption(cacheOption);
    parser.addOption(noCacheOption);
    parser.addOption(noMusicBrainzOption);
    parser.addOption(publishOption);
    parser.addOption(verboseOption);
    parser.process(app);

    if (parser.isSet(verboseOption)) {
        QLoggingCategory::setFilterRules(QStringLiteral("lw.*=true"));
    }

    const lw::core::MonotonicClock clock;
    const qint64 startedAtMs = clock.nowMs();
    const auto sinceStart = [&clock, startedAtMs] { return clock.nowMs() - startedAtMs; };

    const std::unique_ptr<lw::core::IMediaSource> source =
        lw::platform::createMediaSource(clock, parser.value(playerOption));
    if (!source) {
        out() << QStringLiteral("No media source is available for this platform yet.") << Qt::endl;
        return 1;
    }

    lw::core::PlaybackClock playbackClock(clock);
    lw::core::SyncEngine engine(playbackClock);

    lw::lyrics::LrclibClient lrclib;
    lw::lyrics::ParallelAggregator aggregator;
    aggregator.addSource(&lrclib);

    lw::state::LyricsStatePublisher statePublisher;
    std::unique_ptr<lw::state::LocalSocketStateServer> stateServer;
    if (parser.isSet(publishOption)) {
        stateServer = std::make_unique<lw::state::LocalSocketStateServer>(statePublisher);
        if (!stateServer->listen(parser.value(publishOption))) {
            out() << QStringLiteral("Could not serve the state on \"%1\".")
                         .arg(parser.value(publishOption))
                  << Qt::endl;
            return 1;
        }
    }

    lw::notifications::NotificationService notifications;
    lw::notifications::TrayStatusSink traySink;
    lw::notifications::WallpaperStatusSink wallpaperSink;
    ConsoleAlertSink alertSink;
    notifications.addSink(&traySink);
    notifications.addSink(&wallpaperSink);
    notifications.addSink(&alertSink);

    lw::classifier::ContentClassifier contentClassifier;
    std::unique_ptr<lw::classifier::MusicBrainzClient> musicBrainz;
    if (!parser.isSet(noMusicBrainzOption)) {
        musicBrainz = std::make_unique<lw::classifier::MusicBrainzClient>(clock);
        contentClassifier.setMusicLookup(musicBrainz.get());
    }

    std::unique_ptr<lw::lyrics::CachingLyricsProvider> cache;
    lw::core::ILyricsProvider* lyricsProvider = &aggregator;
    if (!parser.isSet(noCacheOption)) {
        cache = std::make_unique<lw::lyrics::CachingLyricsProvider>(aggregator,
                                                                    parser.value(cacheOption));
        lyricsProvider = cache.get();
    }

    // Every lookup carries an id, so an answer that arrives after the song has
    // changed can be recognised as stale and dropped.
    quint64 nextRequestId = 1;
    quint64 currentRequestId = 0;

    QObject::connect(
        source.get(),
        &lw::core::IMediaSource::playbackStateChanged,
        &app,
        [&playbackClock](lw::core::PlaybackState state) { playbackClock.setPlaybackState(state); });

    QObject::connect(source.get(),
                     &lw::core::IMediaSource::positionUpdated,
                     &app,
                     [&playbackClock](qint64 positionMs, qint64 sampledAtMs) {
                         playbackClock.applySample(positionMs, sampledAtMs);
                     });

    QObject::connect(source.get(),
                     &lw::core::IMediaSource::trackChanged,
                     &app,
                     [&](const lw::core::TrackInfo& track) {
                         writeLine(sinceStart(), QStringLiteral("track"), describe(track));

                         if (currentRequestId != 0) {
                             lyricsProvider->cancel(currentRequestId);
                             contentClassifier.cancel(currentRequestId);
                         }
                         playbackClock.reset();
                         notifications.setCurrentTrack(track);
                         statePublisher.beginTrack(track);
                         engine.setTrack(track);

                         if (track.isEmpty()) {
                             currentRequestId = 0;
                             engine.clearLyrics();
                             return;
                         }

                         currentRequestId = nextRequestId++;

                         // Whether this is music decides, later on, whether
                         // the user is told that no lyrics were found. It
                         // runs alongside the lookup rather than gating it.
                         contentClassifier.classify(currentRequestId, track);
                         lyricsProvider->request(currentRequestId, track);
                     });

    QObject::connect(
        lyricsProvider,
        &lw::core::ILyricsProvider::resultReady,
        &app,
        [&](quint64 requestId, const lw::core::LyricsResult& result) {
            if (requestId != currentRequestId) {
                return;  // an answer for a song that is no longer playing
            }

            writeLine(sinceStart(),
                      QStringLiteral("lyrics"),
                      result.found()
                          ? QStringLiteral("%1 from \"%2\"%3")
                                .arg(result.kind() == lw::core::LyricsKind::Synced
                                         ? QStringLiteral("synced")
                                         : QStringLiteral("plain"),
                                     result.providerId,
                                     result.durationMismatch ? QStringLiteral(", timing may be off")
                                                             : QString{})
                          : QStringLiteral("not found"));

            engine.setLyrics(result);
            statePublisher.setLyrics(result.document);

            // Deriving the status from the result in one place
            // is what keeps the four statuses in the brief
            // from being invented twice.
            if (const auto status = lw::notifications::statusForResult(engine.track(), result)) {
                notifications.report(*status);
            }
        });

    QObject::connect(lyricsProvider,
                     &lw::core::ILyricsProvider::requestFailed,
                     &app,
                     [&](quint64 requestId, const lw::core::StatusEvent& status) {
                         if (requestId != currentRequestId) {
                             return;
                         }
                         writeLine(sinceStart(),
                                   QStringLiteral("lyrics"),
                                   QStringLiteral("lookup failed: %1").arg(status.detail));
                         notifications.report(status);
                     });

    QObject::connect(&contentClassifier,
                     &lw::classifier::ContentClassifier::classified,
                     &app,
                     [&](quint64 requestId, lw::classifier::ContentClass result) {
                         if (requestId != currentRequestId) {
                             return;
                         }
                         writeLine(sinceStart(), QStringLiteral("class"), describe(result));
                         notifications.setContentClass(result);
                     });

    QObject::connect(&engine, &lw::core::SyncEngine::activeLineChanged, &app, [&](int index) {
        const auto& lines = engine.document().lines();
        const QString text = index >= 0 && index < lines.size()
                                 ? lines.at(index).text
                                 : QStringLiteral("(before the first line)");
        writeLine(
            sinceStart(), QStringLiteral("line"), QStringLiteral("%1  %2").arg(index, 3).arg(text));
    });

    QObject::connect(&traySink,
                     &lw::notifications::TrayStatusSink::tooltipChanged,
                     &app,
                     [&sinceStart](const QString& tooltip) {
                         writeLine(
                             sinceStart(),
                             QStringLiteral("tray"),
                             QString(tooltip).replace(QLatin1Char('\n'), QStringLiteral(" | ")));
                     });

    QObject::connect(&wallpaperSink,
                     &lw::notifications::WallpaperStatusSink::transientMessageChanged,
                     &app,
                     [&sinceStart](const QString& message) {
                         writeLine(sinceStart(),
                                   QStringLiteral("status"),
                                   message.isEmpty() ? QStringLiteral("(faded)") : message);
                     });

    QObject::connect(&wallpaperSink,
                     &lw::notifications::WallpaperStatusSink::tagsChanged,
                     &app,
                     [&sinceStart](const QStringList& tags) {
                         writeLine(sinceStart(),
                                   QStringLiteral("tags"),
                                   tags.isEmpty() ? QStringLiteral("(none)")
                                                  : tags.join(QStringLiteral(", ")));
                     });

    QObject::connect(source.get(),
                     &lw::core::IMediaSource::playbackStateChanged,
                     &app,
                     [&statePublisher](lw::core::PlaybackState playbackState) {
                         statePublisher.setPlaybackState(playbackState);
                     });

    QObject::connect(&engine,
                     &lw::core::SyncEngine::activeLineChanged,
                     &app,
                     [&statePublisher](int index) { statePublisher.setActiveLineIndex(index); });

    QObject::connect(&wallpaperSink,
                     &lw::notifications::WallpaperStatusSink::transientMessageChanged,
                     &app,
                     [&statePublisher, &wallpaperSink](const QString& message) {
                         statePublisher.setStatus(message, wallpaperSink.tags());
                     });

    QObject::connect(&wallpaperSink,
                     &lw::notifications::WallpaperStatusSink::tagsChanged,
                     &app,
                     [&statePublisher, &wallpaperSink](const QStringList& tags) {
                         statePublisher.setStatus(wallpaperSink.transientMessage(), tags);
                     });

    if (stateServer) {
        QObject::connect(stateServer.get(),
                         &lw::state::LocalSocketStateServer::clientCountChanged,
                         &app,
                         [&sinceStart](int count) {
                             writeLine(sinceStart(),
                                       QStringLiteral("views"),
                                       QStringLiteral("%1 connected").arg(count));
                         });
    }

    source->start();

    writeLine(
        sinceStart(),
        QStringLiteral("started"),
        parser.isSet(noCacheOption)
            ? QStringLiteral("no cache, press Ctrl+C to quit")
            : QStringLiteral("cache at %1, press Ctrl+C to quit").arg(parser.value(cacheOption)));

    return QCoreApplication::exec();
}
