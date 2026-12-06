#include "audio/audio_analyser.h"

#include "audio/fft.h"

#include <algorithm>
#include <cmath>

namespace lw::audio {
namespace {

// How much recent flux the average is taken over: about half a second of
// music at the usual block and hop.
constexpr int kFluxHistory = 48;

// Beats older than this say nothing about the tempo now.
constexpr qint64 kTempoWindowMs = 8000;

// How much of the beat is left a quarter of a second later. It falls rather
// than switches off, so that something bound to it moves.
constexpr double kBeatHalfLifeMs = 160.0;

// What a tempo is reported as. Music outside this is rare, and a measured
// rate outside it is nearly always the same music counted twice over or
// half as often.
constexpr double kSlowestBpm = 50.0;
constexpr double kFastestBpm = 200.0;

// Gaps between onsets worth considering at all, before any folding. A hit
// every eighth of a second is still a tempo; a hit every three seconds is
// two songs.
constexpr double kShortestGapMs = 120.0;
constexpr double kLongestGapMs = 2000.0;

// What counts as full. A band whose magnitudes add up to this is as loud as
// anything the levels will say.
constexpr double kFullScale = 1.0;

// How much of the spectrum has to be new for a beat to be called.
//
// A held note is not perfectly steady from one block to the next: the window
// slides along it and the magnitudes wobble. That wobble is small next to
// the sound making it, and a hit is not, so a beat has to be a jump worth
// this much of everything being heard.
constexpr double kBeatShareOfSpectrum = 0.08;

[[nodiscard]] qreal shaped(double value) {
    // Loudness is heard on a curve, so the numbers are put on one. Without
    // this a quiet passage reads as nothing at all and everything bound to
    // it stands still through half the song.
    const double scaled = std::log10(1.0 + 9.0 * std::clamp(value / kFullScale, 0.0, 1.0));
    return std::clamp(scaled, 0.0, 1.0);
}

[[nodiscard]] qreal smoothed(qreal previous, qreal measured, double keep) {
    const double held = std::clamp(keep, 0.0, 0.95);

    // Rises at once and falls slowly: a beat that arrives late is a beat
    // nobody sees land.
    return measured > previous ? measured : previous * held + measured * (1.0 - held);
}

}  // namespace

bool AnalysisSettings::isUsable() const {
    return isPowerOfTwo(blockSize) && blockSize >= 64 && hopSize > 0 && hopSize <= blockSize &&
           binCount > 0 && binCount <= 128 && binLowHz > 0.0 && binHighHz > binLowHz;
}

AudioAnalyser::AudioAnalyser(QObject* parent) : QObject(parent) {}

void AudioAnalyser::setSettings(const AnalysisSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    m_settings = settings;
    reset();
}

AnalysisSettings AudioAnalyser::settings() const {
    return m_settings;
}

core::RhythmFrame AudioAnalyser::frame() const {
    return m_frame;
}

void AudioAnalyser::reset() {
    m_waiting.clear();
    m_previousMagnitudes.clear();
    m_recentFlux.clear();
    m_beats.clear();
    m_lastBeatMs = -1;
    m_samplesSeen = 0;
    m_frame = {};
    m_music.reset();
    m_gain.reset();

    // Nothing is sent. A frame of zeros looks exactly like a block of
    // silence that was measured, and whoever is listening would take it as
    // proof that something is being heard.
}

void AudioAnalyser::takeSamples(const QList<float>& mono, int sampleRate) {
    if (sampleRate > 0) {
        m_sampleRate = sampleRate;
    }

    // Before anything else, the volume knob is taken out.
    //
    // It has to be here rather than on the levels afterwards: what the
    // player's slider does is scale the waveform, and the band levels are
    // a shaped sum of a transform of it, so scaling them back is not the
    // same operation and does not come to the same answer.
    const double forMs = m_sampleRate > 0 ? mono.size() * 1000.0 / m_sampleRate : 0.0;

    const double gain = m_gain.gainFor(mono.constData(), static_cast<int>(mono.size()), forMs);

    for (const float sample : mono) {
        m_waiting.push_back(static_cast<float>(sample * gain));
    }

    const std::size_t blockSize = static_cast<std::size_t>(m_settings.blockSize);
    const std::size_t hopSize = static_cast<std::size_t>(m_settings.hopSize);

    while (m_waiting.size() >= blockSize) {
        std::vector<float> block(m_waiting.begin(),
                                 m_waiting.begin() + static_cast<std::ptrdiff_t>(blockSize));

        analyseBlock(block);

        m_waiting.erase(m_waiting.begin(),
                        m_waiting.begin() + static_cast<std::ptrdiff_t>(hopSize));
        m_samplesSeen += static_cast<qint64>(hopSize);
    }
}

void AudioAnalyser::analyseBlock(const std::vector<float>& block) {
    const std::vector<float> magnitudes = magnitudeSpectrum(block);
    if (magnitudes.empty()) {
        return;
    }

    const qint64 nowMs = m_sampleRate > 0 ? m_samplesSeen * 1000 / m_sampleRate : 0;

    core::RhythmFrame measured;
    measured.bass = smoothed(m_frame.bass,
                             levelBetween(magnitudes, m_settings.bassFromHz, m_settings.bassToHz),
                             m_settings.levelSmoothing);
    measured.mid = smoothed(m_frame.mid,
                            levelBetween(magnitudes, m_settings.midFromHz, m_settings.midToHz),
                            m_settings.levelSmoothing);
    measured.treble =
        smoothed(m_frame.treble,
                 levelBetween(magnitudes, m_settings.trebleFromHz, m_settings.trebleToHz),
                 m_settings.levelSmoothing);
    measured.bins = binsOf(magnitudes);
    measured.binLowHz = m_settings.binLowHz;
    measured.binHighHz = m_settings.binHighHz;

    // --- the beat ----------------------------------------------------------

    const double jump = flux(magnitudes);

    double average = 0.0;
    for (const double past : m_recentFlux) {
        average += past;
    }
    average = m_recentFlux.empty() ? 0.0 : average / static_cast<double>(m_recentFlux.size());

    double energy = 0.0;
    for (const float magnitude : magnitudes) {
        energy += magnitude;
    }

    const bool loudEnough = jump > average * m_settings.beatSensitivity &&
                            jump > energy * kBeatShareOfSpectrum && jump > 1e-4;
    const bool longEnough = m_lastBeatMs < 0 || nowMs - m_lastBeatMs >= m_settings.minimumBeatGapMs;
    const bool enoughHistory = m_recentFlux.size() >= 8;

    m_recentFlux.push_back(jump);
    while (m_recentFlux.size() > kFluxHistory) {
        m_recentFlux.pop_front();
    }

    qreal strength = m_frame.beatStrength;

    // Whatever is left of the last beat, a hop later.
    const double hopMs = m_sampleRate > 0 ? m_settings.hopSize * 1000.0 / m_sampleRate : 0.0;
    strength = static_cast<qreal>(strength * std::pow(0.5, hopMs / kBeatHalfLifeMs));

    bool landed = false;
    if (loudEnough && longEnough && enoughHistory) {
        landed = true;
        m_lastBeatMs = nowMs;
        m_beats.push_back(nowMs);

        while (!m_beats.empty() && nowMs - m_beats.front() > kTempoWindowMs) {
            m_beats.pop_front();
        }

        const double over = average > 0.0 ? jump / (average * m_settings.beatSensitivity) : 2.0;
        strength = std::clamp(0.45 + 0.35 * (over - 1.0), 0.45, 1.0);
    }

    measured.beatStrength = strength;
    measured.tempoBpm = tempoFromBeats();

    if (measured.tempoBpm > 0.0 && m_lastBeatMs >= 0) {
        const double periodMs = 60000.0 / measured.tempoBpm;
        const double since = static_cast<double>(nowMs - m_lastBeatMs);
        measured.tempoPhase = std::clamp(std::fmod(since, periodMs) / periodMs, 0.0, 1.0);
    }

    // --- and what the music has been doing -----------------------------------

    // Fed from the same block, with how much music a hop is worth as its
    // clock. Driving it by the samples rather than by a timer is what lets
    // a test play a minute through in a millisecond.
    m_music.take(measured.bass, measured.mid, measured.treble, jump, hopMs);

    measured.music = m_music.state();

    m_frame = measured;

    emit analysed(m_frame);
    if (landed) {
        emit beatDetected(m_frame.beatStrength);
    }
    if (m_music.justDropped()) {
        emit dropDetected(m_frame.music.drop);
    }
}

void AudioAnalyser::setInputGainSettings(const InputGainSettings& settings) {
    m_gain.configure(settings);
}

InputGainSettings AudioAnalyser::inputGainSettings() const {
    return m_gain.settings();
}

qreal AudioAnalyser::inputGain() const {
    return m_gain.gain();
}

void AudioAnalyser::setMusicStateSettings(const MusicStateSettings& settings) {
    m_music.configure(settings);
}

MusicStateSettings AudioAnalyser::musicStateSettings() const {
    return m_music.settings();
}

qreal AudioAnalyser::levelBetween(const std::vector<float>& magnitudes,
                                  double fromHz,
                                  double toHz) const {
    const int first = binOfFrequency(fromHz, m_settings.blockSize, m_sampleRate);
    const int last = binOfFrequency(toHz, m_settings.blockSize, m_sampleRate);
    if (last <= first) {
        return 0.0;
    }

    double sum = 0.0;
    for (int bin = first; bin <= last && bin < static_cast<int>(magnitudes.size()); ++bin) {
        sum += magnitudes[static_cast<std::size_t>(bin)];
    }

    // The loudest thing in the band carries most of the answer, and a wide
    // band of nothing much should not add up to something.
    return shaped(sum);
}

QList<qreal> AudioAnalyser::binsOf(const std::vector<float>& magnitudes) const {
    QList<qreal> bins;
    bins.reserve(m_settings.binCount);

    const double low = std::log10(m_settings.binLowHz);
    const double high = std::log10(std::max(m_settings.binLowHz * 2.0, m_settings.binHighHz));
    const double step = (high - low) / m_settings.binCount;

    for (int index = 0; index < m_settings.binCount; ++index) {
        const double fromHz = std::pow(10.0, low + step * index);
        const double toHz = std::pow(10.0, low + step * (index + 1));

        const int first = binOfFrequency(fromHz, m_settings.blockSize, m_sampleRate);
        const int last = std::max(first, binOfFrequency(toHz, m_settings.blockSize, m_sampleRate));

        // The loudest place in the band rather than the average: a band is
        // a bar on a screen, and a bar that answers to its own loudest
        // frequency is the one people recognise.
        double loudest = 0.0;
        for (int bin = first; bin <= last && bin < static_cast<int>(magnitudes.size()); ++bin) {
            loudest =
                std::max(loudest, static_cast<double>(magnitudes[static_cast<std::size_t>(bin)]));
        }

        bins.append(shaped(loudest));
    }

    return bins;
}

double AudioAnalyser::flux(const std::vector<float>& magnitudes) {
    double jump = 0.0;

    if (m_previousMagnitudes.size() == magnitudes.size()) {
        for (std::size_t index = 0; index < magnitudes.size(); ++index) {
            // Only what grew: a sound stopping is not a beat.
            const double difference = magnitudes[index] - m_previousMagnitudes[index];
            if (difference > 0.0) {
                jump += difference;
            }
        }
    }

    m_previousMagnitudes = magnitudes;
    return jump;
}

qreal AudioAnalyser::tempoFromBeats() const {
    if (m_beats.size() < 3) {
        return 0.0;
    }

    std::vector<double> gaps;
    gaps.reserve(m_beats.size());
    for (std::size_t index = 1; index < m_beats.size(); ++index) {
        const double gap = static_cast<double>(m_beats[index] - m_beats[index - 1]);
        if (gap >= kShortestGapMs && gap <= kLongestGapMs) {
            gaps.push_back(gap);
        }
    }

    if (gaps.size() < 2) {
        return 0.0;
    }

    // The middle gap rather than the average: one missed beat doubles a gap
    // and would drag an average halfway to the wrong tempo.
    std::sort(gaps.begin(), gaps.end());
    const double middle = gaps[gaps.size() / 2];
    if (middle <= 0.0) {
        return 0.0;
    }

    // Folded into the range people count in. A drum pattern with something
    // on every half beat is heard as twice the tempo, and a slow one with
    // nothing between beats as half of it; both are the same music, and
    // halving or doubling is what a person tapping along does.
    double bpm = 60000.0 / middle;
    while (bpm > kFastestBpm) {
        bpm /= 2.0;
    }
    while (bpm < kSlowestBpm) {
        bpm *= 2.0;
    }

    return bpm;
}

}  // namespace lw::audio
