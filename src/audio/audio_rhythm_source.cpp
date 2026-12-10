#include "audio/audio_rhythm_source.h"

#include <QMetaObject>
#include <QThread>

#include <algorithm>

namespace lw::audio {
namespace {

// How often what is left of the beat is let down once the music stops.
constexpr int kFadeIntervalMs = 40;

// How much of it is kept each time.
constexpr double kFadeKeep = 0.82;

}  // namespace

AudioRhythmSource::AudioRhythmSource(QObject* parent) : IRhythmSource(parent) {
    qRegisterMetaType<lw::core::RhythmFrame>();
    qRegisterMetaType<QList<float>>();

    m_thread = std::make_unique<QThread>();
    m_thread->setObjectName(QStringLiteral("lw-audio"));

    // Owned by the thread's object tree, so it goes when the thread does.
    m_analyser = new AudioAnalyser;
    m_analyser->moveToThread(m_thread.get());
    connect(m_thread.get(), &QThread::finished, m_analyser, &QObject::deleteLater);

    // Queued by itself, because the two live on different threads: the
    // frame is copied across rather than read across.
    connect(m_analyser, &AudioAnalyser::analysed, this, [this](const core::RhythmFrame& frame) {
        setFrame(frame);
        setActive(true);

        m_fade.stop();
        m_silence.start();
    });

    connect(m_analyser, &AudioAnalyser::beatDetected, this, [this](qreal strength) {
        emit beat(strength);
    });

    // After the frame it came with, which was queued first.
    connect(m_analyser, &AudioAnalyser::struck, this, [this] { emit hit(); });

    m_silence.setSingleShot(true);
    m_silence.setInterval(kSilenceAfterMs);
    connect(&m_silence, &QTimer::timeout, this, [this] {
        // The stream stopped without saying so, which is what a player
        // closing or a device going away looks like.
        silence();
    });

    m_fade.setInterval(kFadeIntervalMs);
    connect(&m_fade, &QTimer::timeout, this, &AudioRhythmSource::fade);

    m_thread->start();
}

AudioRhythmSource::~AudioRhythmSource() {
    m_thread->quit();
    m_thread->wait();
}

void AudioRhythmSource::setSettings(const AnalysisSettings& settings) {
    QMetaObject::invokeMethod(
        m_analyser, [this, settings] { m_analyser->setSettings(settings); }, Qt::QueuedConnection);
}

void AudioRhythmSource::setMusicStateSettings(const MusicStateSettings& settings) {
    QMetaObject::invokeMethod(
        m_analyser,
        [this, settings] { m_analyser->setMusicStateSettings(settings); },
        Qt::QueuedConnection);
}

void AudioRhythmSource::setInputGainSettings(const InputGainSettings& settings) {
    QMetaObject::invokeMethod(
        m_analyser,
        [this, settings] { m_analyser->setInputGainSettings(settings); },
        Qt::QueuedConnection);
}

AnalysisSettings AudioRhythmSource::settings() const {
    // Read across threads on purpose: the settings are written from here
    // and nowhere else, and the analysis only ever reads them.
    return m_analyser->settings();
}

void AudioRhythmSource::takeSamples(const QList<float>& mono, int sampleRate) {
    if (mono.isEmpty()) {
        return;
    }

    QMetaObject::invokeMethod(m_analyser,
                              "takeSamples",
                              Qt::QueuedConnection,
                              Q_ARG(QList<float>, mono),
                              Q_ARG(int, sampleRate));
}

void AudioRhythmSource::silence() {
    m_silence.stop();

    QMetaObject::invokeMethod(m_analyser, "reset", Qt::QueuedConnection);

    // The analysis will send a frame of nothing, but a beat that was
    // halfway through should finish falling rather than stop dead.
    setActive(false);
    m_fade.start();
}

void AudioRhythmSource::fade() {
    core::RhythmFrame fading = frame();

    const auto quieter = [](qreal value) { return value < 0.01 ? 0.0 : value * kFadeKeep; };

    fading.bass = quieter(fading.bass);
    fading.mid = quieter(fading.mid);
    fading.treble = quieter(fading.treble);
    fading.beatStrength = quieter(fading.beatStrength);
    fading.kick = quieter(fading.kick);
    fading.snare = quieter(fading.snare);
    fading.hat = quieter(fading.hat);

    for (qreal& bin : fading.bins) {
        bin = quieter(bin);
    }

    // What a shader reads of it goes quiet with the rest: the spectrum
    // fades towards nothing and the waveform lies flat at once.
    for (float& level : fading.shadertoyFft) {
        level = static_cast<float>(quieter(level));
    }
    fading.shadertoyWave.fill(0.5F);

    const bool gone = fading.bass == 0.0 && fading.mid == 0.0 && fading.treble == 0.0 &&
                      fading.beatStrength == 0.0 && fading.kick == 0.0 &&
                      fading.snare == 0.0 && fading.hat == 0.0;
    if (gone) {
        fading.tempoBpm = 0.0;
        fading.tempoPhase = 0.0;
        m_fade.stop();
    }

    setFrame(fading);
}

}  // namespace lw::audio
