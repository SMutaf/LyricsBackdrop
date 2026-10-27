#pragma once

#include <QList>
#include <QObject>
#include <QString>

#include <memory>

namespace lw::platform {

// The sound this machine is playing.
//
// What comes out of the speakers, never what goes into a microphone: the
// point is to follow the music the user is listening to, and nothing else
// in the room is any of this application's business.
//
// Samples arrive mixed down to one channel, because everything downstream
// measures loudness and frequency and neither has a side. They arrive on
// whatever thread the platform captures on, so a listener on another thread
// connects to this the way it would to anything else: queued.
//
// Nothing is written anywhere. A block is handed over, measured and
// dropped.
class IAudioCapture : public QObject {
    Q_OBJECT

public:
    explicit IAudioCapture(QObject* parent = nullptr) : QObject(parent) {}

    ~IAudioCapture() override = default;

    // Starts listening. False when this machine will not let it, which is a
    // reason to carry on without a beat rather than a reason to stop.
    virtual bool start() = 0;
    virtual void stop() = 0;

    [[nodiscard]] virtual bool isCapturing() const = 0;

    // What it is listening to and how, for a machine where this goes wrong.
    [[nodiscard]] virtual QString describe() const = 0;

signals:
    // A block of sound, and the rate it was sampled at. Both are needed:
    // the device decides the rate and may change it when it changes.
    void samplesReady(const QList<float>& mono, int sampleRate);

    void capturingChanged(bool capturing);

    // The machine started playing through something else. Already followed;
    // reported so that a log can say why the numbers jumped.
    void deviceChanged(const QString& name);
};

// The capture for this platform, or nothing where there is none to be had.
// A desktop with no capture simply has no beat, which every listener is
// already written to expect.
[[nodiscard]] std::unique_ptr<IAudioCapture> createAudioCapture();

}  // namespace lw::platform
