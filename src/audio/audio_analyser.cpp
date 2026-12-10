#include "audio/audio_analyser.h"

#include "audio/fft.h"

#include <algorithm>
#include <cmath>

namespace lw::audio {
namespace {

// How much recent flux the average is taken over: about half a second of
// music, whatever the step.
constexpr double kFluxHistoryMs = 512.0;

// The step the level smoothing is stated over (see AnalysisSettings).
constexpr double kSmoothingStepMs = 512.0 * 1000.0 / 48000.0;

// --- the drums ------------------------------------------------------------
//
// Each drum is its own part of the spectrum listened to for sudden rises,
// the way the beat is but with three differences that are what the
// literature on this agrees on:
//
// - The magnitudes are compressed first, on a logarithm. On the raw numbers
//   a loud bass line outweighs everything above it many times over, and a
//   hi-hat is never heard rising at all; compressed, a rise is a rise
//   wherever it is.
// - Only what rose counts, averaged over the band's own bins, so a wide band
//   is not louder for being wide.
// - A hit is a rise well above what that band has been doing for the last
//   second -- its mean and its spread both, so a busy hi-hat line has to
//   stand out from itself -- and above a floor, so silence never hits.

// How hard the magnitudes are compressed: log(1 + this * magnitude).
constexpr double kCompression = 1000.0;

// How long a band's recent past is.
constexpr double kDrumHistoryMs = 1000.0;

// How far above its mean, in its own spreads, a rise has to be.
constexpr double kDrumSpreads = 1.6;

// The least a rise can be and still be a hit, on the compressed scale.
constexpr double kDrumFloor = 0.12;

// How much of a band's past it needs before it calls anything.
constexpr double kDrumHistoryAtLeastMs = 120.0;

// How much of the biggest rise anywhere in the spectrum, measured plainly
// rather than compressed, a band's own biggest has to be. A sound starting
// abruptly spills a little into every bin, and on the compressed scale a
// little out of nothing is a rise as big as a real one: a snare starting
// would be heard as a kick too. Measured plainly the spill is a few
// hundredths of the hit, which is what tells them apart.
constexpr double kDrumShareOfLoudest = 0.15;

// What Shadertoy hands a shader: 512 values of spectrum and of waveform.
// The spectrum is a browser's analyser's: smoothed by 0.8 once a frame at
// sixty frames a second, and put on nothing to one from -100 to -30
// decibels.
constexpr std::size_t kShadertoyWidth = 512;
constexpr double kShadertoySmoothing = 0.8;
constexpr double kShadertoyFrameMs = 1000.0 / 60.0;
constexpr double kShadertoyQuietestDb = -100.0;
constexpr double kShadertoyLoudestDb = -30.0;

// How a browser's magnitudes stand to ours: its Blackman window keeps
// about 0.42 of a sine and it divides by the whole block, where ours keeps
// half and is scaled back to one.
constexpr double kShadertoyScale = 0.21;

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

AudioAnalyser::AudioAnalyser(QObject* parent) : QObject(parent) {
    // A kick is its thump, below the bass line's notes; a snare is the
    // rattle of its wires, above most of a voice's weight; a hi-hat is the
    // top of the spectrum and nearly nothing else.
    m_drums[0].fromHz = 40.0;
    m_drums[0].toHz = 150.0;
    m_drums[0].gapMs = 110.0;
    m_drums[0].halfLifeMs = 150.0;

    m_drums[1].fromHz = 1500.0;
    m_drums[1].toHz = 6000.0;
    m_drums[1].gapMs = 100.0;
    m_drums[1].halfLifeMs = 130.0;

    m_drums[2].fromHz = 7000.0;
    m_drums[2].toHz = 16000.0;
    m_drums[2].gapMs = 60.0;
    m_drums[2].halfLifeMs = 80.0;
}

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
    for (Drum& drum : m_drums) {
        drum.recent.clear();
        drum.lastMs = -1;
    }
    m_previousCompressed.clear();
    m_shadertoySmoothed.clear();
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
    const double hopMs = m_sampleRate > 0 ? m_settings.hopSize * 1000.0 / m_sampleRate : 0.0;

    // The smoothing, for a step of this length.
    const double keep = hopMs > 0.0 ? std::pow(std::clamp(m_settings.levelSmoothing, 0.0, 0.95),
                                               hopMs / kSmoothingStepMs)
                                    : m_settings.levelSmoothing;

    core::RhythmFrame measured;
    measured.bass = smoothed(m_frame.bass,
                             levelBetween(magnitudes, m_settings.bassFromHz, m_settings.bassToHz),
                             keep);
    measured.mid = smoothed(m_frame.mid,
                            levelBetween(magnitudes, m_settings.midFromHz, m_settings.midToHz),
                            keep);
    measured.treble =
        smoothed(m_frame.treble,
                 levelBetween(magnitudes, m_settings.trebleFromHz, m_settings.trebleToHz),
                 keep);
    measured.bins = binsOf(magnitudes);
    measured.binLowHz = m_settings.binLowHz;
    measured.binHighHz = m_settings.binHighHz;

    forShadertoy(magnitudes, block, hopMs, measured);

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

    const std::size_t history =
        hopMs > 0.0 ? static_cast<std::size_t>(std::max(8.0, std::round(kFluxHistoryMs / hopMs)))
                    : 48U;

    m_recentFlux.push_back(jump);
    while (m_recentFlux.size() > history) {
        m_recentFlux.pop_front();
    }

    qreal strength = m_frame.beatStrength;

    // Whatever is left of the last beat, a hop later.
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

    // --- the drums ---------------------------------------------------------

    // What rose since the step before, everywhere, on the compressed scale.
    // Alongside, the same rises measured plainly, to tell where the sound
    // really is.
    std::vector<float> rises(magnitudes.size(), 0.0F);
    std::vector<float> plainRises(magnitudes.size(), 0.0F);
    float highest = 0.0F;
    {
        const bool comparable = m_previousCompressed.size() == magnitudes.size();
        m_previousCompressed.resize(magnitudes.size(), 0.0F);
        for (std::size_t index = 0; index < magnitudes.size(); ++index) {
            const auto now = static_cast<float>(std::log1p(kCompression * magnitudes[index]));
            if (comparable) {
                rises[index] = std::max(0.0F, now - m_previousCompressed[index]);
                const auto before = static_cast<float>(
                    std::expm1(static_cast<double>(m_previousCompressed[index])) / kCompression);
                plainRises[index] = std::max(0.0F, magnitudes[index] - before);
                highest = std::max(highest, plainRises[index]);
            }
            m_previousCompressed[index] = now;
        }
    }

    bool drummed = false;
    measured.kick = heardDrum(m_drums[0], rises, plainRises, highest, nowMs, hopMs, m_frame.kick, drummed);
    measured.snare = heardDrum(m_drums[1], rises, plainRises, highest, nowMs, hopMs, m_frame.snare, drummed);
    measured.hat = heardDrum(m_drums[2], rises, plainRises, highest, nowMs, hopMs, m_frame.hat, drummed);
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
    if (landed || drummed) {
        emit struck();
    }
}

void AudioAnalyser::forShadertoy(const std::vector<float>& magnitudes,
                                 const std::vector<float>& block,
                                 double hopMs,
                                 core::RhythmFrame& measured) {
    const std::size_t count = kShadertoyWidth;
    const std::size_t have = magnitudes.size();
    if (have == 0 || block.empty()) {
        return;
    }

    if (m_shadertoySmoothed.size() != count) {
        m_shadertoySmoothed.assign(count, 0.0);
    }

    // A browser smooths once for every frame it draws; this is once a hop,
    // so the same smoothing is taken for however long a hop is.
    const double keep =
        hopMs > 0.0 ? std::pow(kShadertoySmoothing, hopMs / kShadertoyFrameMs) : kShadertoySmoothing;

    measured.shadertoyFft.resize(static_cast<qsizetype>(count));
    for (std::size_t index = 0; index < count; ++index) {
        // The same range, from nothing to half the sample rate, in 512:
        // each value is the bins of ours that fall in it, averaged.
        const std::size_t from = index * have / count;
        const std::size_t to = std::max(from + 1, (index + 1) * have / count);

        double sum = 0.0;
        for (std::size_t bin = from; bin < std::min(to, have); ++bin) {
            sum += magnitudes[bin];
        }
        const double plain = sum / static_cast<double>(to - from);

        double& smoothed = m_shadertoySmoothed[index];
        smoothed = keep * smoothed + (1.0 - keep) * plain;

        // Ours reads a sine at full scale as one; a browser's, through its
        // own window and scale, as about a fifth of that. Put on its scale
        // first so that the decibels mean what a shader written for it
        // expects them to mean.
        const double decibels =
            20.0 * std::log10(std::max(smoothed * kShadertoyScale, 1.0e-12));
        const double level =
            (decibels - kShadertoyQuietestDb) / (kShadertoyLoudestDb - kShadertoyQuietestDb);
        measured.shadertoyFft[static_cast<qsizetype>(index)] =
            static_cast<float>(std::clamp(level, 0.0, 1.0));
    }

    // The waveform: the latest samples, with a half for silence.
    measured.shadertoyWave.resize(static_cast<qsizetype>(count));
    const std::size_t start = block.size() > count ? block.size() - count : 0;
    for (std::size_t index = 0; index < count; ++index) {
        const std::size_t at = start + index;
        const float sample = at < block.size() ? block[at] : 0.0F;
        measured.shadertoyWave[static_cast<qsizetype>(index)] =
            std::clamp(0.5F + 0.5F * sample, 0.0F, 1.0F);
    }
}

qreal AudioAnalyser::heardDrum(Drum& drum,
                               const std::vector<float>& rises,
                               const std::vector<float>& plainRises,
                               float highest,
                               qint64 nowMs,
                               double hopMs,
                               qreal before,
                               bool& landed) {
    const int first = std::max(
        1, binOfFrequency(drum.fromHz, m_settings.blockSize, m_sampleRate));
    const int last = std::min(static_cast<int>(rises.size()) - 1,
                              binOfFrequency(drum.toHz, m_settings.blockSize, m_sampleRate));

    // What is left of the last hit, a step later.
    qreal strength =
        static_cast<qreal>(before * std::pow(0.5, hopMs / std::max(1.0, drum.halfLifeMs)));
    if (strength < 0.005) {
        strength = 0.0;
    }

    if (last < first) {
        return strength;
    }

    const std::size_t width = static_cast<std::size_t>(last - first + 1);

    // How much of the band rose since the step before, on average, and the
    // sharpest of it.
    double rose = 0.0;
    float sharpest = 0.0F;
    for (std::size_t index = 0; index < width; ++index) {
        const auto bin = static_cast<std::size_t>(first) + index;
        rose += rises[bin];
        sharpest = std::max(sharpest, plainRises[bin]);
    }
    rose /= static_cast<double>(width);

    const bool itsOwn = highest > 0.0F && sharpest >= kDrumShareOfLoudest * highest;

    // Against what the band has been doing.
    double mean = 0.0;
    for (const double past : drum.recent) {
        mean += past;
    }
    mean = drum.recent.empty() ? 0.0 : mean / static_cast<double>(drum.recent.size());

    double spread = 0.0;
    for (const double past : drum.recent) {
        spread += (past - mean) * (past - mean);
    }
    spread = drum.recent.empty() ? 0.0 : std::sqrt(spread / static_cast<double>(drum.recent.size()));

    const double threshold = std::max(kDrumFloor, mean + kDrumSpreads * spread);
    const bool known =
        hopMs > 0.0 && static_cast<double>(drum.recent.size()) * hopMs >= kDrumHistoryAtLeastMs;
    const bool apart =
        drum.lastMs < 0 || static_cast<double>(nowMs - drum.lastMs) >= drum.gapMs;

    drum.recent.push_back(rose);
    const std::size_t keepMost =
        hopMs > 0.0 ? static_cast<std::size_t>(std::max(8.0, kDrumHistoryMs / hopMs)) : 190U;
    while (drum.recent.size() > keepMost) {
        drum.recent.pop_front();
    }

    if (known && apart && itsOwn && rose > threshold) {
        drum.lastMs = nowMs;
        landed = true;

        // How far over, on the same scale the beat uses: a hit is at least
        // a clear one, and a hit twice what it needed to be is full.
        const double over = rose / threshold;
        strength = std::max(strength, static_cast<qreal>(std::clamp(0.45 + 0.55 * (over - 1.0), 0.45, 1.0)));
    }

    return strength;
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
