#pragma once

#include "platform/i_audio_capture.h"

#include <QMutex>
#include <QString>
#include <QThread>

#include <atomic>
#include <memory>

namespace lw::platform {

// What the speakers are playing, through the loopback the audio engine
// offers: the same mix the user hears, read from the device that is playing
// it rather than from anything that records.
//
// It runs its own thread. The engine hands over a few milliseconds at a
// time and expects to be read promptly; doing that where the window is
// drawn would mean dropped audio whenever anything else took a moment.
//
// The thread asks the device for whatever has arrived and waits a few
// milliseconds when nothing has. That is a loop, and the one place in this
// application that has one: an audio device has nothing else to offer, and
// the wait is what the engine itself is built around.
class WindowsAudioCapture final : public IAudioCapture {
    Q_OBJECT

public:
    explicit WindowsAudioCapture(QObject* parent = nullptr);
    ~WindowsAudioCapture() override;

    bool start() override;
    void stop() override;

    [[nodiscard]] bool isCapturing() const override;
    [[nodiscard]] QString describe() const override;

    // How much sound is read before it is handed over. Small enough that a
    // beat is not heard late -- every millisecond here is a millisecond the
    // picture is behind the sound -- and large enough that the handing over
    // is not the expensive part.
    static constexpr int kChunkMs = 10;

private:
    class Reader;

    void setDiagnostics(const QString& text);

    std::unique_ptr<QThread> m_thread;

    // Lives on that thread.
    Reader* m_reader = nullptr;

    std::atomic_bool m_capturing{false};

    mutable QMutex m_lock;
    QString m_diagnostics;
};

}  // namespace lw::platform
