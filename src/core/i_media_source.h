#pragma once

#include "core/enums.h"
#include "core/media_player.h"
#include "core/track_info.h"

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace lw::core {

// What the application knows about the currently playing media.
//
// Implementations are platform specific (Windows media session manager, MPRIS
// over D-Bus) and publish exactly three kinds of information. They pass
// everything through unchanged: no filtering of advertisements or non-music
// videos, and no title cleanup.
//
// Platform callbacks often arrive on background threads. Implementations must
// marshal them onto the thread that owns the object before touching state or
// emitting any of these signals.
class IMediaSource : public QObject {
    Q_OBJECT

public:
    explicit IMediaSource(QObject* parent = nullptr) : QObject(parent) {}

    virtual void start() = 0;
    virtual void stop() = 0;

    // The players open now, and the id of the one the song is taken from,
    // empty while it is taken from none. A source that only ever has one
    // place to look has nothing to say here.
    [[nodiscard]] virtual QList<MediaPlayer> players() const { return {}; }
    [[nodiscard]] virtual QString followedPlayer() const { return {}; }

    // The players the song is never taken from, by id, open or not.
    virtual void setIgnoredPlayers(const QStringList& ids) { Q_UNUSED(ids) }

signals:
    // Which players are open, what one of them is doing, or which of them
    // the song is taken from is another than before.
    void playersChanged();

    // Emitted once the metadata has settled. Metadata frequently arrives in
    // pieces, so implementations debounce before publishing.
    void trackChanged(const lw::core::TrackInfo& track);

    void playbackStateChanged(lw::core::PlaybackState state);

    // `positionMs` is the playback position, `sampledAtMs` the monotonic
    // timestamp at which it was valid. The core needs both to extrapolate the
    // current position without polling.
    void positionUpdated(qint64 positionMs, qint64 sampledAtMs);

    // The album art, as the bytes of whatever image format the platform
    // handed over, or empty when there is none.
    //
    // Bytes rather than an image because nothing in `core` may depend on the
    // GUI, and because a source has them as bytes anyway: decoding one is
    // the job of whoever wants to look at it.
    //
    // It arrives after the track does, often well after, so it is a signal of
    // its own rather than a field on the metadata.
    void artworkChanged(const QByteArray& imageData);
};

}  // namespace lw::core
