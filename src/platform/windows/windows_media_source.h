#pragma once

#include "core/i_media_source.h"

#include <QObject>

#include <memory>

namespace lw::core {
class IClock;
}  // namespace lw::core

namespace lw::platform {

// Media source backed by the Global System Media Transport Controls, the same
// session information Windows itself shows in its media overlay. Every player
// that registers with the system is visible through it, including Spotify and
// browsers playing YouTube Music. Windows has an opinion on which of them is
// the current one; which one is followed is decided by PlayerSelector, from
// that and from which the user has turned off.
//
// Windows delivers its notifications on thread pool threads. Everything that
// touches this object's state, and every signal it emits, is marshaled onto
// the thread that owns the object first, so callers see the IMediaSource
// contract on their own thread.
//
// The WinRT dependency is hidden behind a private implementation so that no
// other module sees platform headers.
class WindowsMediaSource final : public core::IMediaSource {
    Q_OBJECT

public:
    // The clock supplies the monotonic timestamps reported alongside playback
    // positions. It must outlive this object.
    explicit WindowsMediaSource(const core::IClock& clock, QObject* parent = nullptr);
    ~WindowsMediaSource() override;

    // Starting twice, or stopping without having started, is harmless.
    void start() override;
    void stop() override;

    [[nodiscard]] bool isRunning() const;

    // Players are named by the id Windows knows their application by, such
    // as "Spotify.exe" or "Chrome".
    [[nodiscard]] QList<core::MediaPlayer> players() const override;
    [[nodiscard]] QString followedPlayer() const override;
    void setIgnoredPlayers(const QStringList& ids) override;

    // The one player to follow whatever the others do. Empty means the
    // selection rules decide.
    void setPreferredPlayer(const QString& id);

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

}  // namespace lw::platform
