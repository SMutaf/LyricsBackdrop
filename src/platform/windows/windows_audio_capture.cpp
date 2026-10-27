#include "platform/windows/windows_audio_capture.h"

#include <QLoggingCategory>
#include <QMutexLocker>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>
#include <windows.h>

// After windows.h, and in this order: the audio engine's own headers build
// on the COM ones.
// clang-format off
#include <objbase.h>
#include <mmreg.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
// clang-format on

#include <winrt/base.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logAudio, "lw.platform.audio")

// A second of room in the engine's buffer. The reader empties it many times
// a second; this is only how far behind it may fall before the engine
// starts dropping sound.
constexpr REFERENCE_TIME kBufferDuration = 10'000'000;

// What a stream of floating point samples is called inside the extended
// format description. Written out rather than taken from the driver
// headers, which would have to be included whole for one constant.
constexpr GUID kFloatSubFormat = {
    0x00000003, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};

void waitFor(int milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

[[nodiscard]] QString nameOf(IMMDevice* device) {
    if (device == nullptr) {
        return {};
    }

    winrt::com_ptr<IPropertyStore> properties;
    if (FAILED(device->OpenPropertyStore(STGM_READ, properties.put()))) {
        return {};
    }

    PROPVARIANT value;
    PropVariantInit(&value);

    QString name;
    if (SUCCEEDED(properties->GetValue(PKEY_Device_FriendlyName, &value)) &&
        value.vt == VT_LPWSTR) {
        name = QString::fromWCharArray(value.pwszVal);
    }

    PropVariantClear(&value);
    return name;
}

// Told when the machine starts playing through something else.
//
// It carries no state of its own beyond a flag: following the change means
// opening the new device, and that is the reader's work rather than the
// shell's thread's.
class DefaultDeviceWatcher final : public IMMNotificationClient {
public:
    explicit DefaultDeviceWatcher(std::atomic_bool& changed) : m_changed(changed) {}

    // IUnknown
    ULONG STDMETHODCALLTYPE AddRef() override {
        return ++m_references;
    }

    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG left = --m_references;
        if (left == 0) {
            delete this;
        }
        return left;
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** result) override {
        if (result == nullptr) {
            return E_POINTER;
        }

        if (id == __uuidof(IUnknown) || id == __uuidof(IMMNotificationClient)) {
            *result = static_cast<IMMNotificationClient*>(this);
            AddRef();
            return S_OK;
        }

        *result = nullptr;
        return E_NOINTERFACE;
    }

    // IMMNotificationClient
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow flow,
                                                     ERole role,
                                                     LPCWSTR deviceId) override {
        Q_UNUSED(deviceId)

        if (flow == eRender && (role == eConsole || role == eMultimedia)) {
            m_changed.store(true);
        }
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR deviceId, DWORD state) override {
        Q_UNUSED(deviceId)
        Q_UNUSED(state)
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR deviceId) override {
        Q_UNUSED(deviceId)
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR deviceId) override {
        Q_UNUSED(deviceId)
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR deviceId,
                                                     const PROPERTYKEY key) override {
        Q_UNUSED(deviceId)
        Q_UNUSED(key)
        return S_OK;
    }

private:
    ~DefaultDeviceWatcher() = default;

    std::atomic<ULONG> m_references{1};
    std::atomic_bool& m_changed;
};

}  // namespace

// Everything that touches the audio engine, on the thread that may wait.
class WindowsAudioCapture::Reader final : public QObject {
    Q_OBJECT

public:
    explicit Reader(std::atomic_bool& capturing) : m_capturing(capturing) {}

    [[nodiscard]] bool isStopping() const {
        return m_stopping.load();
    }

    void askToStop() {
        m_stopping.store(true);
    }

signals:
    void samplesReady(const QList<float>& mono, int sampleRate);
    void deviceChanged(const QString& name);
    void failed(const QString& reason);
    void listening(const QString& device, int sampleRate, int channels);

public slots:

    void run() {
        // The thread of its own has an apartment of its own.
        const HRESULT started = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        const bool ours = SUCCEEDED(started);

        while (!m_stopping.load()) {
            if (!listen()) {
                // Nothing to listen to this moment: a device being swapped
                // looks exactly like this, so it is worth another try
                // rather than the end of it.
                waitFor(500);
                continue;
            }
        }

        m_capturing.store(false);

        if (ours) {
            CoUninitialize();
        }
    }

private:
    // Opens the default device and reads it until something changes or the
    // reader is asked to stop. False when it could not be opened at all.
    bool listen() {
        winrt::com_ptr<IMMDeviceEnumerator> devices;
        if (FAILED(CoCreateInstance(
                __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(devices.put())))) {
            emit failed(QStringLiteral("the audio device list could not be opened"));
            return false;
        }

        winrt::com_ptr<IMMDevice> device;
        if (FAILED(devices->GetDefaultAudioEndpoint(eRender, eConsole, device.put()))) {
            emit failed(QStringLiteral("this machine is not playing through anything"));
            return false;
        }

        // What the device says it is playing. Asked of a client that is then
        // thrown away: a client whose Initialize failed cannot be asked
        // again, so each attempt gets one of its own.
        WAVEFORMATEX* mixed = nullptr;
        {
            winrt::com_ptr<IAudioClient> asking;
            if (FAILED(device->Activate(
                    __uuidof(IAudioClient), CLSCTX_ALL, nullptr, asking.put_void())) ||
                FAILED(asking->GetMixFormat(&mixed)) || mixed == nullptr) {
                emit failed(QStringLiteral("the device would not say what it is playing"));
                return false;
            }
        }

        const int sampleRate = static_cast<int>(mixed->nSamplesPerSec);

        // The mix first, because it is what the device is actually doing.
        // Then plain stereo, because some endpoints report a mix the engine
        // will not hand back: this machine's speakers describe themselves as
        // eight channels and refuse to be listened to in eight.
        WAVEFORMATEXTENSIBLE stereo{};
        stereoFloat(stereo, sampleRate);

        winrt::com_ptr<IAudioClient> client;
        const WAVEFORMATEX* chosen = nullptr;
        HRESULT opened = E_FAIL;

        for (const WAVEFORMATEX* candidate : {static_cast<const WAVEFORMATEX*>(mixed),
                                              reinterpret_cast<const WAVEFORMATEX*>(&stereo)}) {
            winrt::com_ptr<IAudioClient> attempt;
            if (FAILED(device->Activate(
                    __uuidof(IAudioClient), CLSCTX_ALL, nullptr, attempt.put_void()))) {
                continue;
            }

            opened = attempt->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                         AUDCLNT_STREAMFLAGS_LOOPBACK,
                                         kBufferDuration,
                                         0,
                                         const_cast<WAVEFORMATEX*>(candidate),
                                         nullptr);
            if (SUCCEEDED(opened)) {
                client = attempt;
                chosen = candidate;
                break;
            }
        }

        if (client == nullptr || chosen == nullptr) {
            emit failed(QStringLiteral("%1 would not be listened to (0x%2)")
                            .arg(nameOf(device.get()))
                            .arg(static_cast<quint32>(opened), 8, 16, QLatin1Char('0')));
            CoTaskMemFree(mixed);
            return false;
        }

        const int channels = static_cast<int>(chosen->nChannels);
        const int bits = static_cast<int>(chosen->wBitsPerSample);
        const bool isFloat = isFloatFormat(chosen);

        CoTaskMemFree(mixed);

        if (!isFloat && bits != 16) {
            emit failed(QStringLiteral("this device plays in a format this cannot read"));
            return false;
        }

        winrt::com_ptr<IAudioCaptureClient> capture;
        if (FAILED(client->GetService(__uuidof(IAudioCaptureClient), capture.put_void()))) {
            emit failed(QStringLiteral("the device would not hand over what it is playing"));
            return false;
        }

        std::atomic_bool deviceSwapped{false};

        // Refcounted the way COM objects are, and let go of below.
        winrt::com_ptr<IMMNotificationClient> watcher;
        watcher.attach(new DefaultDeviceWatcher(deviceSwapped));
        devices->RegisterEndpointNotificationCallback(watcher.get());

        const QString name = nameOf(device.get());
        emit listening(name, sampleRate, channels);
        emit deviceChanged(name);

        client->Start();
        m_capturing.store(true);

        read(capture.get(), deviceSwapped, sampleRate, channels, bits, isFloat);

        client->Stop();
        m_capturing.store(false);

        devices->UnregisterEndpointNotificationCallback(watcher.get());

        return true;
    }

    void read(IAudioCaptureClient* capture,
              const std::atomic_bool& deviceSwapped,
              int sampleRate,
              int channels,
              int bits,
              bool isFloat) {
        const int chunkSamples = std::max(1, sampleRate * WindowsAudioCapture::kChunkMs / 1000);

        QList<float> waiting;
        waiting.reserve(chunkSamples * 2);

        while (!m_stopping.load() && !deviceSwapped.load()) {
            UINT32 packetFrames = 0;
            if (FAILED(capture->GetNextPacketSize(&packetFrames))) {
                return;
            }

            if (packetFrames == 0) {
                waitFor(WindowsAudioCapture::kChunkMs / 2);
                continue;
            }

            while (packetFrames > 0) {
                BYTE* data = nullptr;
                UINT32 frames = 0;
                DWORD flags = 0;

                const HRESULT got = capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr);
                if (got == AUDCLNT_S_BUFFER_EMPTY) {
                    break;
                }
                if (FAILED(got)) {
                    // The device went away mid-sentence, which is what
                    // unplugging headphones looks like from here.
                    return;
                }

                const bool silent = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0;
                appendMono(waiting, data, frames, channels, bits, isFloat, silent);

                capture->ReleaseBuffer(frames);

                while (waiting.size() >= chunkSamples) {
                    QList<float> chunk = waiting.mid(0, chunkSamples);
                    waiting.remove(0, chunkSamples);

                    emit samplesReady(chunk, sampleRate);
                }

                if (FAILED(capture->GetNextPacketSize(&packetFrames))) {
                    return;
                }
            }
        }
    }

    // Two channels of floating point at the device's own rate: the plainest
    // thing the engine understands, and all that is wanted here anyway.
    static void stereoFloat(WAVEFORMATEXTENSIBLE& format, int sampleRate) {
        format.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
        format.Format.nChannels = 2;
        format.Format.nSamplesPerSec = static_cast<DWORD>(sampleRate);
        format.Format.wBitsPerSample = 32;
        format.Format.nBlockAlign =
            static_cast<WORD>(format.Format.nChannels * format.Format.wBitsPerSample / 8);
        format.Format.nAvgBytesPerSec = format.Format.nSamplesPerSec * format.Format.nBlockAlign;
        format.Format.cbSize = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);

        format.Samples.wValidBitsPerSample = format.Format.wBitsPerSample;
        format.dwChannelMask = SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
        format.SubFormat = kFloatSubFormat;
    }

    [[nodiscard]] static bool isFloatFormat(const WAVEFORMATEX* format) {
        if (format->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) {
            return true;
        }

        if (format->wFormatTag == WAVE_FORMAT_EXTENSIBLE) {
            const auto* extended = reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(format);
            return IsEqualGUID(extended->SubFormat, kFloatSubFormat) != 0;
        }

        return false;
    }

    // One channel out of however many, because loudness and frequency have
    // no side. Silence is still samples: a stream of nothing is how this
    // knows the music stopped.
    static void appendMono(QList<float>& out,
                           const BYTE* data,
                           UINT32 frames,
                           int channels,
                           int bits,
                           bool isFloat,
                           bool silent) {
        if (silent || data == nullptr) {
            out.append(QList<float>(static_cast<qsizetype>(frames), 0.0F));
            return;
        }

        for (UINT32 frame = 0; frame < frames; ++frame) {
            double sum = 0.0;

            for (int channel = 0; channel < channels; ++channel) {
                const std::size_t index = static_cast<std::size_t>(frame) * channels + channel;

                if (isFloat) {
                    sum += reinterpret_cast<const float*>(data)[index];
                } else if (bits == 16) {
                    sum += reinterpret_cast<const qint16*>(data)[index] / 32768.0;
                }
            }

            out.append(static_cast<float>(channels > 0 ? sum / channels : 0.0));
        }
    }

    std::atomic_bool& m_capturing;
    std::atomic_bool m_stopping{false};
};

WindowsAudioCapture::WindowsAudioCapture(QObject* parent) : IAudioCapture(parent) {
    qRegisterMetaType<QList<float>>();
}

WindowsAudioCapture::~WindowsAudioCapture() {
    stop();
}

bool WindowsAudioCapture::start() {
    if (m_thread) {
        return true;
    }

    m_thread = std::make_unique<QThread>();
    m_thread->setObjectName(QStringLiteral("lw-audio-capture"));

    m_reader = new Reader(m_capturing);
    m_reader->moveToThread(m_thread.get());

    connect(m_thread.get(), &QThread::finished, m_reader, &QObject::deleteLater);
    connect(m_thread.get(), &QThread::started, m_reader, &Reader::run);

    connect(m_reader, &Reader::samplesReady, this, &IAudioCapture::samplesReady);

    connect(m_reader, &Reader::deviceChanged, this, [this](const QString& name) {
        qCInfo(logAudio) << "listening to" << name;
        emit deviceChanged(name);
        emit capturingChanged(true);
    });

    connect(
        m_reader, &Reader::listening, this, [this](const QString& device, int rate, int channels) {
            setDiagnostics(QStringLiteral("listening to %1 at %2 Hz, %3 channels")
                               .arg(device)
                               .arg(rate)
                               .arg(channels));
        });

    connect(m_reader, &Reader::failed, this, [this](const QString& reason) {
        qCWarning(logAudio) << reason;
        setDiagnostics(reason);
        emit capturingChanged(false);
    });

    m_thread->start();
    return true;
}

void WindowsAudioCapture::stop() {
    if (!m_thread) {
        return;
    }

    m_reader->askToStop();
    m_thread->quit();
    m_thread->wait();

    m_reader = nullptr;
    m_thread.reset();

    m_capturing.store(false);
    emit capturingChanged(false);
}

bool WindowsAudioCapture::isCapturing() const {
    return m_capturing.load();
}

QString WindowsAudioCapture::describe() const {
    const QMutexLocker locked(&m_lock);
    return m_diagnostics.isEmpty() ? QStringLiteral("not listening") : m_diagnostics;
}

void WindowsAudioCapture::setDiagnostics(const QString& text) {
    const QMutexLocker locked(&m_lock);
    m_diagnostics = text;
}

std::unique_ptr<IAudioCapture> createAudioCapture() {
    return std::make_unique<WindowsAudioCapture>();
}

}  // namespace lw::platform

#include "windows_audio_capture.moc"
