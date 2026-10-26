// Debug tool: prints everything the platform media source reports.
//
// Start it, then play something in Spotify, a browser or any other player and
// watch the events arrive. It exists to make the media source verifiable
// before there is any user interface.

#include "core/enums.h"
#include "core/i_media_source.h"
#include "core/monotonic_clock.h"
#include "core/track_info.h"
#include "platform/media_source_factory.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QLoggingCategory>
#include <QMetaEnum>
#include <QObject>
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

QString describe(const lw::core::TrackInfo& track) {
    if (track.isEmpty()) {
        return QStringLiteral("(nothing playing)");
    }

    return QStringLiteral("title=\"%1\" artist=\"%2\" album=\"%3\" duration=%4ms source=\"%5\"")
        .arg(track.title, track.artist, track.album)
        .arg(track.durationMs)
        .arg(track.sourceApp);
}

QString describe(lw::core::PlaybackState state) {
    return QString::fromUtf8(
        QMetaEnum::fromType<lw::core::PlaybackState>().valueToKey(static_cast<int>(state)));
}

}  // namespace

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("lyrics-wallpaper-media-monitor"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LW_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Prints the events reported by the platform media source."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption playerOption(
        QStringList{QStringLiteral("p"), QStringLiteral("player")},
        QStringLiteral("Follow only this player. On Linux this is an MPRIS bus name such as "
                       "org.mpris.MediaPlayer2.spotify; Windows chooses the session itself and "
                       "ignores the option."),
        QStringLiteral("name"));
    parser.addOption(playerOption);

    const QCommandLineOption quietOption(
        QStringList{QStringLiteral("q"), QStringLiteral("quiet")},
        QStringLiteral("Do not print the media source's own diagnostics, such as which players "
                       "were discovered."));
    parser.addOption(quietOption);

    parser.process(app);

    // The backends report player discovery and selection through this
    // category, which is exactly what makes a Linux setup with several players
    // understandable from the outside.
    if (!parser.isSet(quietOption)) {
        QLoggingCategory::setFilterRules(QStringLiteral("lw.platform.media.debug=true\n"
                                                        "lw.platform.media.info=true"));
    }

    const lw::core::MonotonicClock clock;
    const qint64 startedAtMs = clock.nowMs();
    const auto sinceStart = [&clock, startedAtMs] { return clock.nowMs() - startedAtMs; };

    const QString preferredPlayer = parser.value(playerOption);
    const std::unique_ptr<lw::core::IMediaSource> source =
        lw::platform::createMediaSource(clock, preferredPlayer);
    if (!source) {
        out() << QStringLiteral("No media source is available for this platform yet.") << Qt::endl;
        return 1;
    }

    QObject::connect(source.get(),
                     &lw::core::IMediaSource::trackChanged,
                     &app,
                     [&sinceStart](const lw::core::TrackInfo& track) {
                         writeLine(sinceStart(), QStringLiteral("track"), describe(track));
                     });

    QObject::connect(source.get(),
                     &lw::core::IMediaSource::playbackStateChanged,
                     &app,
                     [&sinceStart](lw::core::PlaybackState state) {
                         writeLine(sinceStart(), QStringLiteral("state"), describe(state));
                     });

    QObject::connect(
        source.get(),
        &lw::core::IMediaSource::positionUpdated,
        &app,
        [&sinceStart](qint64 positionMs, qint64 sampledAtMs) {
            writeLine(
                sinceStart(),
                QStringLiteral("position"),
                QStringLiteral("position=%1ms sampledAt=%2ms").arg(positionMs).arg(sampledAtMs));
        });

    source->start();

    writeLine(sinceStart(),
              QStringLiteral("started"),
              preferredPlayer.isEmpty()
                  ? QStringLiteral("listening for media events, press Ctrl+C to quit")
                  : QStringLiteral("listening to \"%1\" only, press Ctrl+C to quit")
                        .arg(preferredPlayer));

    return QCoreApplication::exec();
}
