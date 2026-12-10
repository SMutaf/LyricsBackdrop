#include "style/wave_strings.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::style {
namespace {

// How often the level is written down for the strings that run late, and
// how far back it is kept. Half a second covers five strings a hundred
// milliseconds apart with room to spare.
constexpr int kHistoryStepMs = 20;
constexpr int kHistoryMs = 900;

// Under this much, a string is straight and nothing is left to draw.
constexpr qreal kStill = 0.002;

[[nodiscard]] qreal towards(qreal held, qreal wanted, int overMs, int elapsedMs) {
    if (overMs <= 0) {
        return wanted;
    }

    const qreal step = 1.0 - std::exp(-static_cast<double>(elapsedMs) / (overMs / 3.0));
    return held + (wanted - held) * step;
}

// Which of the spectrum's bands covers that frequency. The bands are
// log-spaced between the two ends the analyser was given, which is why this
// is a logarithm rather than a division.
[[nodiscard]] qreal bandAt(const core::RhythmFrame& frame, qreal hertz) {
    if (frame.bins.isEmpty() || frame.binLowHz <= 0.0 || frame.binHighHz <= frame.binLowHz) {
        return -1.0;
    }

    const qreal low = std::log10(frame.binLowHz);
    const qreal high = std::log10(frame.binHighHz);
    const qreal at = std::log10(std::clamp(hertz, frame.binLowHz, frame.binHighHz));

    return (at - low) / (high - low) * (frame.bins.size() - 1);
}

}  // namespace

const QList<SourceRange>& sourceRanges() {
    // What each source listens to. Everything that decides what a guitar is
    // is here and nowhere else.
    static const QList<SourceRange> ranges = {
        {WaveSource::Guitar, 200.0, 2000.0},
        {WaveSource::Bass, 30.0, 250.0},
        {WaveSource::Treble, 4000.0, 12000.0},
        {WaveSource::Beat, 0.0, 0.0},
        {WaveSource::Kick, 0.0, 0.0},
        {WaveSource::Snare, 0.0, 0.0},
        {WaveSource::HiHat, 0.0, 0.0},
    };

    return ranges;
}

QString nameOfWaveSource(WaveSource source) {
    switch (source) {
    case WaveSource::Bass:
        return QStringLiteral("bass");
    case WaveSource::Treble:
        return QStringLiteral("treble");
    case WaveSource::Beat:
        return QStringLiteral("beat");
    case WaveSource::Kick:
        return QStringLiteral("kick");
    case WaveSource::Snare:
        return QStringLiteral("snare");
    case WaveSource::HiHat:
        return QStringLiteral("hihat");
    case WaveSource::Guitar:
        break;
    }

    return QStringLiteral("guitar");
}

WaveSource waveSourceFromName(const QString& name) {
    for (const SourceRange& range : sourceRanges()) {
        if (nameOfWaveSource(range.source) == name) {
            return range.source;
        }
    }

    return WaveSource::Guitar;
}

qreal levelOf(const core::RhythmFrame& frame, WaveSource source) {
    switch (source) {
    case WaveSource::Beat:
        return std::clamp<qreal>(frame.beatStrength, 0.0, 1.0);
    case WaveSource::Kick:
        return std::clamp<qreal>(frame.kick, 0.0, 1.0);
    case WaveSource::Snare:
        return std::clamp<qreal>(frame.snare, 0.0, 1.0);
    case WaveSource::HiHat:
        return std::clamp<qreal>(frame.hat, 0.0, 1.0);
    default:
        break;
    }

    SourceRange wanted;
    for (const SourceRange& range : sourceRanges()) {
        if (range.source == source) {
            wanted = range;
            break;
        }
    }

    // The spectrum where there is one, which is what lets a range mean the
    // frequencies it says rather than whatever band happens to be nearest.
    const qreal from = bandAt(frame, wanted.lowHz);
    const qreal to = bandAt(frame, wanted.highHz);

    if (from >= 0.0 && to > from) {
        const int first = std::max(0, static_cast<int>(std::floor(from)));
        const int last =
            std::min(static_cast<int>(frame.bins.size()) - 1, static_cast<int>(std::ceil(to)));

        qreal loudest = 0.0;
        for (int bin = first; bin <= last; ++bin) {
            loudest = std::max(loudest, frame.bins.at(bin));
        }

        return std::clamp<qreal>(loudest, 0.0, 1.0);
    }

    // No spectrum to read: the three levels every source reports are close
    // enough to the ranges above to stand in for them.
    switch (source) {
    case WaveSource::Bass:
        return std::clamp<qreal>(frame.bass, 0.0, 1.0);
    case WaveSource::Treble:
        return std::clamp<qreal>(frame.treble, 0.0, 1.0);
    default:
        return std::clamp<qreal>(frame.mid, 0.0, 1.0);
    }
}

QString nameOfStringMode(StringMode mode) {
    switch (mode) {
    case StringMode::Fan:
        return QStringLiteral("fan");
    case StringMode::Echo:
        return QStringLiteral("echo");
    case StringMode::Ribbon:
        break;
    }

    return QStringLiteral("ribbon");
}

StringMode stringModeFromName(const QString& name) {
    if (name == QStringLiteral("fan")) {
        return StringMode::Fan;
    }
    if (name == QStringLiteral("echo")) {
        return StringMode::Echo;
    }

    return StringMode::Ribbon;
}

bool StringSettings::isUsable() const {
    return count >= 1 && count <= 6 && waves > 0.0 && amplitude > 0.0 && maxHeight > 0.0;
}

qreal waveAt(qreal along, qreal waves, qreal phaseOne, qreal phaseTwo) {
    const qreal place = std::clamp<qreal>(along, 0.0, 1.0);

    // Held at both ends and widest in the middle, which is what keeps a
    // string a string rather than a band across the screen.
    const qreal window = std::pow(std::sin(std::numbers::pi * place), WaveStrings::kWindowPower);

    const qreal first = std::sin(2.0 * std::numbers::pi * waves * place + phaseOne);
    const qreal second =
        std::sin(2.0 * std::numbers::pi * waves * WaveStrings::kSecondWaveRatio * place + phaseTwo);

    return window * (first + second) / 2.0;
}

void WaveStrings::configure(const StringSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    m_settings = settings;
}

StringSettings WaveStrings::settings() const {
    return m_settings;
}

void WaveStrings::reset() {
    m_level = 0.0;
    m_history.clear();
    m_carriedMs = 0.0;
}

void WaveStrings::remember(qreal level, int elapsedMs) {
    m_carriedMs += elapsedMs;

    while (m_carriedMs >= kHistoryStepMs) {
        m_carriedMs -= kHistoryStepMs;
        m_history.prepend(level);
    }

    const int kept = kHistoryMs / kHistoryStepMs;
    while (m_history.size() > kept) {
        m_history.removeLast();
    }
}

void WaveStrings::advance(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    // Silence when nothing is listening: strings nobody is playing go
    // straight rather than holding what they had.
    const qreal heard = active ? levelOf(frame, m_settings.source) : 0.0;

    const bool rising = heard > m_level;
    m_level = towards(m_level, heard, rising ? kAttackMs : kReleaseMs, elapsedMs);

    if (!rising && m_level < kStill) {
        m_level = 0.0;
    }

    remember(m_level, elapsedMs);

    // The two waves travel in opposite directions, so the beating between
    // them never settles into a picture.
    const qreal seconds = elapsedMs / 1000.0;
    const qreal turn = 2.0 * std::numbers::pi * kTravelPerSecond * seconds;

    m_phaseOne = std::fmod(m_phaseOne + turn, 2.0 * std::numbers::pi);
    m_phaseTwo = std::fmod(m_phaseTwo - turn * kSecondWaveRatio + 4.0 * std::numbers::pi,
                           2.0 * std::numbers::pi);
}

qreal WaveStrings::levelFor(int string) const {
    if (m_settings.mode != StringMode::Echo || string <= 0) {
        return m_level;
    }

    // The level as it was a moment ago, so the movement travels down the
    // set rather than arriving everywhere at once.
    const int back = string * kEchoPerStringMs / kHistoryStepMs;
    if (back <= 0 || m_history.isEmpty()) {
        return m_level;
    }

    return m_history.at(std::min(back, static_cast<int>(m_history.size()) - 1));
}

qreal WaveStrings::amplitudeOf(int string) const {
    if (string < 0 || string >= m_settings.count) {
        return 0.0;
    }

    qreal size = levelFor(string) * m_settings.amplitude;

    if (m_settings.mode == StringMode::Fan) {
        // Smaller the further down, which is what makes a set of strings
        // read as one thing opening out.
        size *= std::pow(kFanPerString, string);
    }

    // However loud it gets, no further than this.
    return std::min(size, m_settings.maxHeight);
}

qreal WaveStrings::fadeOf(int string) const {
    if (string < 0 || string >= m_settings.count) {
        return 0.0;
    }

    return std::pow(kFadePerString, string);
}

qreal WaveStrings::displacementAt(int string, qreal along) const {
    return amplitudeOf(string) * waveAt(along, m_settings.waves, m_phaseOne, m_phaseTwo);
}

qreal WaveStrings::energyOf(int string) const {
    if (string < 0 || string >= m_settings.count) {
        return 0.0;
    }

    return std::clamp<qreal>(levelFor(string), 0.0, 1.0);
}

qreal WaveStrings::phaseOne() const {
    return m_phaseOne;
}

qreal WaveStrings::phaseTwo() const {
    return m_phaseTwo;
}

bool WaveStrings::isAtRest() const {
    if (m_level > 0.0) {
        return false;
    }

    // A string that runs late is still moving while the level it is
    // following is still on its way down the history.
    for (const qreal level : m_history) {
        if (level > 0.0) {
            return false;
        }
    }

    return true;
}

}  // namespace lw::style
