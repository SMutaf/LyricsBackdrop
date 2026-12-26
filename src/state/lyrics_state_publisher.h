#pragma once

#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/track_info.h"
#include "state/lyrics_state.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

namespace lw::state {

// The writable side of the stream: where the application puts what it knows.
//
// It holds the state and reports which part of it changed, and nothing else.
// Transports observe it: one hands the state straight to a view in the same
// process, another writes it to a socket. Adding a third changes nothing here.
//
// Every setter ignores a value that is already current, so a transport never
// carries a message that says nothing. Where a playing song is goes stale by
// itself and is always passed on.
class LyricsStatePublisher : public QObject {
    Q_OBJECT

public:
    explicit LyricsStatePublisher(QObject* parent = nullptr);

    [[nodiscard]] const LyricsState& state() const;

    void setTrack(const core::TrackInfo& track);
    void setLyrics(const core::LyricsDocument& document);
    void setActiveLineIndex(int index);

    // Where the song has reached, as of now. Sent when it jumps rather than
    // as it runs: see LyricsState::positionMs.
    void setPositionMs(qint64 positionMs);

    // How far ahead of the song the words are shown: see
    // LyricsState::aheadMs.
    void setAheadMs(qint64 aheadMs);
    void setPlaybackState(core::PlaybackState playbackState);
    void setStatus(const QString& message, const QStringList& tags);
    void setStyle(const QJsonObject& style);

    // A colour taken from the album art, or empty once there is none.
    void setAccentColor(const QString& color);

    // Where the album art is, as a file both sides can open.
    void setArtworkPath(const QString& path);
    void setLyricsVisible(bool visible);

    // Set by whatever watches the desktop on this platform.
    void setDesktopVisible(bool visible);

    // A new song: the lines, the current line and the statuses of the
    // previous one all stop applying at once. Doing it in one call means a
    // view never sees the new track beside the old track's lyrics.
    void beginTrack(const core::TrackInfo& track);

signals:
    void fieldChanged(lw::state::StateField field, const lw::state::LyricsState& state);

private:
    void announce(StateField field);

    LyricsState m_state;
};

}  // namespace lw::state
