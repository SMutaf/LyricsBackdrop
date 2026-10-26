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

#include <QCoreApplication>
#include <QMetaEnum>
#include <QObject>
#include <QString>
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

    const lw::core::MonotonicClock clock;
    const qint64 startedAtMs = clock.nowMs();
    const auto sinceStart = [&clock, startedAtMs] { return clock.nowMs() - startedAtMs; };

    const std::unique_ptr<lw::core::IMediaSource> source = lw::platform::createMediaSource(clock);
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
              QStringLiteral("listening for media events, press Ctrl+C to quit"));

    return QCoreApplication::exec();
}
