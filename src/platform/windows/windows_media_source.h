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
// browsers playing YouTube Music. Windows decides which session is current.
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

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

}  // namespace lw::platform
