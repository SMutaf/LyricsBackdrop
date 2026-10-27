#include "platform/i_audio_capture.h"

#include <QLoggingCategory>

#ifdef LW_HAS_PULSE
#include <QList>
#include <QThread>

#include <atomic>
#include <memory>
#include <vector>

#include <pulse/error.h>
#include <pulse/simple.h>
#endif

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logAudio, "lw.platform.audio")

#ifdef LW_HAS_PULSE

// The sound server's own name for "whatever the default sink is playing".
// Following it by name is what follows the user changing their output
// device: the name keeps meaning the new one.
constexpr const char* kDefaultMonitor = "@DEFAULT_MONITOR@";

constexpr int kSampleRate = 48000;
constexpr int kChunkMs = 20;

// What the speakers are playing, through the monitor the sound server
// offers for exactly this. Never a microphone: the monitor of a sink is the
// mix going out of it.
class PulseAudioCapture final : public IAudioCapture {
    Q_OBJECT

public:
    explicit PulseAudioCapture(QObject* parent = nullptr) : IAudioCapture(parent) {
        qRegisterMetaType<QList<float>>();
    }

    ~PulseAudioCapture() override {
        stop();
    }

    bool start() override {
        if (m_thread) {
            return true;
        }

        m_stopping.store(false);
        m_thread = std::make_unique<QThread>();
        m_thread->setObjectName(QStringLiteral("lw-audio-capture"));

        connect(m_thread.get(), &QThread::started, this, &PulseAudioCapture::run,
                Qt::DirectConnection);

        m_thread->start();
        return true;
    }

    void stop() override {
        if (!m_thread) {
            return;
        }

        m_stopping.store(true);
        m_thread->quit();
        m_thread->wait();
        m_thread.reset();

        m_capturing.store(false);
        emit capturingChanged(false);
    }

    [[nodiscard]] bool isCapturing() const override {
        return m_capturing.load();
    }

    [[nodiscard]] QString describe() const override {
        return m_capturing.load()
                   ? QStringLiteral("listening to the default sink's monitor at %1 Hz")
                         .arg(kSampleRate)
                   : QStringLiteral("not listening");
    }

private slots:
    void run() {
        const pa_sample_spec spec{PA_SAMPLE_FLOAT32NE, kSampleRate, 1};

        int error = 0;
        pa_simple* stream = pa_simple_new(nullptr,
                                          "lyrics-wallpaper",
                                          PA_STREAM_RECORD,
                                          kDefaultMonitor,
                                          "beat detection",
                                          &spec,
                                          nullptr,
                                          nullptr,
                                          &error);
        if (stream == nullptr) {
            qCWarning(logAudio) << "could not listen to the default sink:"
                                << pa_strerror(error);
            return;
        }

        m_capturing.store(true);
        emit capturingChanged(true);
        emit deviceChanged(QStringLiteral("the default sink's monitor"));

        const int chunkSamples = kSampleRate * kChunkMs / 1000;
        std::vector<float> block(static_cast<std::size_t>(chunkSamples));

        while (!m_stopping.load()) {
            if (pa_simple_read(stream, block.data(), block.size() * sizeof(float), &error) < 0) {
                qCWarning(logAudio) << "the monitor stopped:" << pa_strerror(error);
                break;
            }

            emit samplesReady(QList<float>(block.begin(), block.end()), kSampleRate);
        }

        pa_simple_free(stream);

        m_capturing.store(false);
        emit capturingChanged(false);
    }

private:
    std::unique_ptr<QThread> m_thread;
    std::atomic_bool m_stopping{false};
    std::atomic_bool m_capturing{false};
};

#endif  // LW_HAS_PULSE

// What a desktop with no sound server this build can reach has: no beat,
// said out loud rather than pretended.
class NoAudioCapture final : public IAudioCapture {
    Q_OBJECT

public:
    explicit NoAudioCapture(QObject* parent = nullptr) : IAudioCapture(parent) {}

    bool start() override {
        qCInfo(logAudio) << "this build has no way to listen to the sound on this desktop";
        return false;
    }

    void stop() override {}

    [[nodiscard]] bool isCapturing() const override {
        return false;
    }

    [[nodiscard]] QString describe() const override {
        return QStringLiteral("built without a way to listen to this desktop's sound");
    }
};

}  // namespace

std::unique_ptr<IAudioCapture> createAudioCapture() {
#ifdef LW_HAS_PULSE
    return std::make_unique<PulseAudioCapture>();
#else
    return std::make_unique<NoAudioCapture>();
#endif
}

}  // namespace lw::platform

#include "linux_audio_capture.moc"
