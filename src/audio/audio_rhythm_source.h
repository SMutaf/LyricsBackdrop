#pragma once

#include "audio/audio_analyser.h"
#include "core/i_rhythm_source.h"

#include <QList>
#include <QObject>
#include <QTimer>

#include <memory>

class QThread;

namespace lw::audio {

// The beat, as heard in the sound coming out of the speakers.
//
// It owns the thread the analysis runs on. Audio arrives in small blocks
// many times a second and a transform of each one is real work; doing it
// where the window is drawn would show up as the window stuttering on every
// beat, which is the one thing a thing that draws beats must not do.
//
// Nothing of the audio leaves the analysis. Samples are measured and
// dropped; what crosses back to this thread is seven numbers and a list of
// band levels.
class AudioRhythmSource final : public core::IRhythmSource {
    Q_OBJECT

public:
    explicit AudioRhythmSource(QObject* parent = nullptr);
    ~AudioRhythmSource() override;

    // Applied to the analysis, which starts again from nothing.
    void setSettings(const AnalysisSettings& settings);
    [[nodiscard]] AnalysisSettings settings() const;

    // How eager the build-up and the drop are. Applied without starting
    // anything again: they are a judgement about what has been heard, not a
    // change to how it is heard.
    void setMusicStateSettings(const MusicStateSettings& settings);

    // And how the volume knob is taken out of what was captured.
    void setInputGainSettings(const InputGainSettings& settings);

    // How long without a sample before this decides nothing is playing.
    static constexpr int kSilenceAfterMs = 400;

public slots:
    // Samples from wherever they come from, already mixed down to one
    // channel. Safe to call from the thread that captured them.
    void takeSamples(const QList<float>& mono, int sampleRate);

    // Nothing is playing. Said out loud rather than waited for, by whoever
    // knows the music stopped.
    void silence();

private:
    void fade();

    std::unique_ptr<QThread> m_thread;

    // Lives on that thread and is destroyed with it.
    AudioAnalyser* m_analyser = nullptr;

    // Turns "no samples for a while" into "nothing is playing", which is
    // what a stream that simply stops looks like from here.
    QTimer m_silence;

    // Whatever the beat was, let down gently rather than dropped.
    QTimer m_fade;
};

}  // namespace lw::audio
