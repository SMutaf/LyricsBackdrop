#pragma once

#include "audio/input_gain.h"
#include "audio/music_state_analyser.h"
#include "core/i_rhythm_source.h"

#include <QList>
#include <QObject>
#include <QtGlobal>

#include <array>
#include <deque>
#include <vector>

namespace lw::audio {

// What the analysis is asked to measure.
//
// The ranges are settings rather than constants because what counts as bass
// is a matter of taste, and because a test wants to put a sine in one band
// and nothing in the others.
struct AnalysisSettings {
    // Samples per transform, a power of two. Bigger hears lower frequencies
    // apart; smaller answers sooner.
    int blockSize = 2048;

    // How far the block moves each time. An eighth of the block means an
    // answer every five milliseconds or so at the usual sample rate. That
    // is far more often than any screen is redrawn, and it is not for the
    // screen: it is how late a hit can be heard after it is played. At a
    // quarter of the block it was up to eleven milliseconds, out of a
    // budget of about forty-five before anybody can see a picture lagging
    // the sound it answers.
    int hopSize = 256;

    // How many log-spaced bands the spectrum is reported as. Up to a
    // hundred and twenty-eight, which is more bars than any screen needs.
    int binCount = 32;

    double binLowHz = 30.0;
    double binHighHz = 16000.0;

    double bassFromHz = 20.0;
    double bassToHz = 250.0;
    double midFromHz = 250.0;
    double midToHz = 4000.0;
    double trebleFromHz = 4000.0;
    double trebleToHz = 16000.0;

    // How much of the previous answer each level keeps, from nothing to
    // almost everything, over a step of the old length (512 samples at
    // 48 kHz). Measured in time rather than in steps, so a shorter step
    // does not make the levels fall faster. A level with no smoothing at
    // all flickers on music that is perfectly steady.
    double levelSmoothing = 0.4;

    // How far above its recent average the spectrum has to jump for a beat
    // to be called.
    double beatSensitivity = 1.6;

    // Two beats closer together than this are one beat heard twice.
    int minimumBeatGapMs = 180;

    [[nodiscard]] bool isUsable() const;
};

// The sound, as the thing bound to it needs to hear it.
//
// Samples in, frames out: levels, a beat, a tempo and the spectrum. It keeps
// no audio. A block is measured, the numbers are kept and the samples are
// dropped, which is also why nothing here can record anything.
//
// Everything is driven by the samples themselves rather than by a clock, so
// a test can play ten seconds of a pulse train through it in a millisecond
// and get exactly what a real ten seconds would have given.
class AudioAnalyser : public QObject {
    Q_OBJECT

public:
    explicit AudioAnalyser(QObject* parent = nullptr);

    void setSettings(const AnalysisSettings& settings);
    [[nodiscard]] AnalysisSettings settings() const;

    // How eager the build-up and the drop are. They are a judgement rather
    // than a measurement, so they are the one thing about the music state
    // anybody is offered.
    void setMusicStateSettings(const MusicStateSettings& settings);
    [[nodiscard]] MusicStateSettings musicStateSettings() const;

    // Undoing the player's volume knob, which is in front of everything
    // else here because what is captured is what came out of the speakers.
    void setInputGainSettings(const InputGainSettings& settings);
    [[nodiscard]] InputGainSettings inputGainSettings() const;

    // What it is multiplying by at the moment, for a meter to show.
    [[nodiscard]] qreal inputGain() const;

    // What the last block came to, for a caller that drives this directly
    // rather than listening.
    [[nodiscard]] core::RhythmFrame frame() const;

public slots:
    // However many samples arrived, already mixed down to one channel.
    // Whatever does not fill a block waits for the samples that follow it.
    void takeSamples(const QList<float>& mono, int sampleRate);

    // Nothing is playing any more: let go of what was heard. Says nothing
    // afterwards, because having heard nothing is not something heard.
    void reset();

signals:
    void analysed(const lw::core::RhythmFrame& frame);
    void beatDetected(qreal strength);

    // A drop landed. The frame carries it too, held for a breath, so this
    // is for whoever wants the moment rather than the value.
    void dropDetected(qreal strength);

    // The beat, or any of the drums, landed in the frame just sent.
    void struck();

private:
    void analyseBlock(const std::vector<float>& block);
    [[nodiscard]] qreal levelBetween(const std::vector<float>& magnitudes,
                                     double fromHz,
                                     double toHz) const;
    [[nodiscard]] QList<qreal> binsOf(const std::vector<float>& magnitudes) const;
    [[nodiscard]] double flux(const std::vector<float>& magnitudes);
    [[nodiscard]] qreal tempoFromBeats() const;

    // One drum: a part of the spectrum, listened to for sudden rises.
    struct Drum {
        double fromHz = 0.0;
        double toHz = 0.0;

        // The shortest gap between two hits of it, and how quickly what
        // is left of a hit falls away.
        double gapMs = 100.0;
        double halfLifeMs = 150.0;

        std::deque<double> recent;
        qint64 lastMs = -1;
    };

    // How hard a drum is sounding now: what is left of its last hit, or a
    // new one if one just landed.
    // The spectrum and the waveform the way Shadertoy hands them over.
    void forShadertoy(const std::vector<float>& magnitudes,
                      const std::vector<float>& block,
                      double hopMs,
                      core::RhythmFrame& measured);

    [[nodiscard]] qreal heardDrum(Drum& drum,
                                  const std::vector<float>& rises,
                                  const std::vector<float>& plainRises,
                                  float highest,
                                  qint64 nowMs,
                                  double hopMs,
                                  qreal before,
                                  bool& landed);

    AnalysisSettings m_settings;

    int m_sampleRate = 48000;

    // Samples waiting to fill a block, and how many have gone through in
    // total. The count is the clock: a beat at sample ten thousand happened
    // when the music was ten thousand samples old, whoever is playing it.
    std::deque<float> m_waiting;
    qint64 m_samplesSeen = 0;

    std::vector<float> m_previousMagnitudes;

    // Recent flux, for the average a beat has to stand out from.
    std::deque<double> m_recentFlux;

    // When the recent beats landed, in milliseconds of music.
    std::deque<qint64> m_beats;
    qint64 m_lastBeatMs = -1;

    // The kick, the snare and the hi-hat, and the compressed spectrum of
    // the step before, which is what they rise from.
    std::array<Drum, 3> m_drums;
    std::vector<float> m_previousCompressed;

    // The Shadertoy spectrum before it is put in decibels: smoothed on the
    // plain magnitudes, the way a browser's analyser does.
    std::vector<double> m_shadertoySmoothed;

    core::RhythmFrame m_frame;

    // What the music has been doing over the last several seconds, which is
    // worked out from the same blocks and rides out on the same frame.
    MusicStateAnalyser m_music;

    // And what the samples were multiplied by before any of it.
    InputGain m_gain;
};

}  // namespace lw::audio
