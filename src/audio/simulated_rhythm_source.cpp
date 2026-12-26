#include "audio/simulated_rhythm_source.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::audio {
namespace {

// Often enough to look continuous on any screen, and the same rate the real
// analysis answers at.
constexpr int kTickMs = 16;

// How much of the beat is left a sixth of a second later.
constexpr double kBeatHalfLifeMs = 170.0;

[[nodiscard]] qreal wave(double phase, double from, double to) {
    const double shaped = 0.5 + 0.5 * std::sin(phase * 2.0 * std::numbers::pi);
    return from + (to - from) * shaped;
}

}  // namespace

SimulatedRhythmSource::SimulatedRhythmSource(QObject* parent) : IRhythmSource(parent) {
    m_timer.setInterval(kTickMs);
    connect(&m_timer, &QTimer::timeout, this, [this] { advance(kTickMs); });
}

qreal SimulatedRhythmSource::bpm() const {
    return m_bpm;
}

void SimulatedRhythmSource::setBpm(qreal bpm) {
    m_bpm = std::clamp<qreal>(bpm, 40.0, 220.0);
}

int SimulatedRhythmSource::binCount() const {
    return m_binCount;
}

void SimulatedRhythmSource::setBinCount(int count) {
    m_binCount = std::clamp(count, 1, 128);
}

bool SimulatedRhythmSource::isRunning() const {
    return m_timer.isActive();
}

void SimulatedRhythmSource::setRunning(bool running) {
    if (running == isRunning()) {
        return;
    }

    if (running) {
        m_timer.start();
        setActive(true);
        return;
    }

    m_timer.stop();
    setActive(false);

    // Back to nothing, so that whatever was bound to it settles rather than
    // freezing mid-pulse.
    setFrame({});
    m_elapsedMs = 0;
    m_lastBeat = -1;
    m_music.reset();
}

void SimulatedRhythmSource::hold() {
    m_timer.stop();
    setActive(true);
}

void SimulatedRhythmSource::setMusicStateSettings(const MusicStateSettings& settings) {
    m_music.configure(settings);
}

void SimulatedRhythmSource::advance(qint64 elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    m_elapsedMs += elapsedMs;

    const double periodMs = 60000.0 / m_bpm;
    const double beatsSoFar = static_cast<double>(m_elapsedMs) / periodMs;
    const qint64 beatNumber = static_cast<qint64>(std::floor(beatsSoFar));

    core::RhythmFrame invented = frame();
    invented.tempoBpm = m_bpm;
    invented.tempoPhase = std::clamp(beatsSoFar - static_cast<double>(beatNumber), 0.0, 1.0);

    const bool landed = beatNumber != m_lastBeat;
    m_lastBeat = beatNumber;

    const double sinceBeatMs = static_cast<double>(m_elapsedMs) - beatNumber * periodMs;
    const double decay = std::pow(0.5, sinceBeatMs / kBeatHalfLifeMs);

    // Every fourth beat is the one people nod to, so it hits harder.
    const double accent = (beatNumber % 4 == 0) ? 1.0 : 0.72;
    invented.beatStrength = std::clamp(decay * accent, 0.0, 1.0);

    // An invented beat is a kick: there is nothing else to hear.
    invented.kick = invented.beatStrength;

    // The bass follows the beat; the rest rolls underneath at its own pace,
    // so that three things bound to three bands do not move as one.
    invented.bass = std::clamp(0.25 + 0.7 * invented.beatStrength, 0.0, 1.0);
    invented.mid = wave(static_cast<double>(m_elapsedMs) / 2300.0, 0.2, 0.7);
    invented.treble = wave(static_cast<double>(m_elapsedMs) / 1100.0, 0.1, 0.55);

    QList<qreal> bins;
    bins.reserve(m_binCount);
    for (int index = 0; index < m_binCount; ++index) {
        const double place = m_binCount > 1 ? static_cast<double>(index) / (m_binCount - 1) : 0.0;

        // Loud at the bottom, quieter towards the top, with a hump that
        // travels across the bars.
        const double tilt = std::pow(1.0 - place, 1.6);
        const double travelling =
            wave(static_cast<double>(m_elapsedMs) / 1700.0 - place * 1.5, 0.0, 1.0);

        bins.append(std::clamp(0.15 + 0.85 * tilt * (0.35 + 0.65 * travelling) *
                                          (0.5 + 0.5 * invented.beatStrength),
                               0.0,
                               1.0));
    }
    invented.bins = bins;

    // The same ends the real analysis spreads its bands between, so that
    // anything reading a range of frequencies reads the same range here.
    invented.binLowHz = 30.0;
    invented.binHighHz = 16000.0;

    // And what a Shadertoy shader reads, made from the same bands: each of
    // its 512 values, which are spread evenly up to half of 48 kHz, takes
    // the band its frequency falls in. The waveform is a low note and a
    // higher one over it, as loud as the bass and the treble.
    constexpr int kShadertoyWidth = 512;
    constexpr double kNyquistHz = 24000.0;
    const double lowLog = std::log10(invented.binLowHz);
    const double highLog = std::log10(invented.binHighHz);

    invented.shadertoyFft.resize(kShadertoyWidth);
    invented.shadertoyWave.resize(kShadertoyWidth);
    for (int index = 0; index < kShadertoyWidth; ++index) {
        const double hertz = (index + 0.5) * kNyquistHz / kShadertoyWidth;
        const double along =
            (std::log10(std::clamp(hertz, invented.binLowHz, invented.binHighHz)) - lowLog) /
            (highLog - lowLog);
        const int band = std::clamp(static_cast<int>(along * bins.size()), 0,
                                    static_cast<int>(bins.size()) - 1);
        const double fade = hertz > invented.binHighHz ? 0.3 : 1.0;
        invented.shadertoyFft[index] = static_cast<float>(bins.at(band) * fade);

        const double seconds = static_cast<double>(m_elapsedMs) / 1000.0 + index / 48000.0;
        const double sample =
            0.6 * invented.bass * std::sin(2.0 * std::numbers::pi * 110.0 * seconds) +
            0.25 * invented.treble * std::sin(2.0 * std::numbers::pi * 1760.0 * seconds);
        invented.shadertoyWave[index] = static_cast<float>(std::clamp(0.5 + 0.5 * sample, 0.0, 1.0));
    }

    // And through the same music-state analyser the real sound goes
    // through, so the editor's preview is driven by the thing being
    // shipped rather than by a second guess at it. What stands in for how
    // much the spectrum jumped is the beat: a pretence that beats is a
    // pretence that is being struck.
    m_music.take(invented.bass,
                 invented.mid,
                 invented.treble,
                 0.35 * invented.beatStrength * invented.bass,
                 static_cast<double>(elapsedMs));

    invented.music = m_music.state();

    setFrame(invented);

    if (landed) {
        emit beat(invented.beatStrength);
        emit hit();
    }
}

}  // namespace lw::audio
