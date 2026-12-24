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

// The view's only window onto the application.
//
// One implementation hands the state over directly, for when the view runs in
// the same process. Another receives it over a local socket, for when the view
// lives inside the desktop shell. The view cannot tell which it has, which is
// the point: the same view code serves both.
class ILyricsStateSource : public QObject {
    Q_OBJECT

public:
    explicit ILyricsStateSource(QObject* parent = nullptr) : QObject(parent) {}

    // The current state in full. Correct to read at any time, including
    // before anything has been received, where it is the default state.
    [[nodiscard]] virtual LyricsState state() const = 0;

    // Whether the state being reported is live. Always true when the view is
    // in the same process; for a socket it says whether the application is
    // there, so the view can fade out rather than freeze on a stale line.
    [[nodiscard]] virtual bool isConnected() const = 0;

signals:
    // One signal per part of the state, so the view is told what changed
    // rather than having to compare.
    void trackChanged(const lw::core::TrackInfo& track);
    void lyricsChanged(const lw::core::LyricsDocument& document);
    void activeLineChanged(int index);

    // The song has reached there. Sent when the position jumps rather than
    // as it runs: a view carries it forward on its own clock.
    void positionChanged(qint64 positionMs);

    // The words are shown that far ahead of the song from now on.
    void aheadChanged(qint64 aheadMs);
    void playbackStateChanged(lw::core::PlaybackState state);
    void statusChanged(const QString& message, const QStringList& tags);
    void styleChanged(const QJsonObject& style);
    void accentColorChanged(const QString& color);

    // The album art is in that file now, or there is none.
    void artworkChanged(const QString& path);
    void lyricsVisibilityChanged(bool visible);

    // Something is covering the desktop, or no longer is. The view stops
    // animating entirely while it is.
    void desktopVisibilityChanged(bool visible);

    // The whole state at once, which is what arrives on connecting. A view
    // rebuilds itself from this rather than from seven separate signals.
    void stateReplaced(const lw::state::LyricsState& state);

    void connectedChanged(bool connected);
};

}  // namespace lw::state
