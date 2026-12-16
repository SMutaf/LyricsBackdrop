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

// How often the bell writes its bands down for the ends that hear late, and
// how far back it keeps them: the longest spread there is, and a step.
constexpr int kBandStepMs = 10;
constexpr int kBandHistoryMs = 220;

// How long the bell takes to forget how loud the song has been, and the
// least it measures against, so that the hiss of a quiet passage is not
// blown up into a wave.
constexpr qreal kForgetLoudestMs = 4000.0;
constexpr qreal kQuietestLoudest = 0.2;

// How sharply the outline goes to nothing at the ends.
constexpr qreal kBellEndPower = 6.0;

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
    case StringMode::Bell:
        return QStringLiteral("bell");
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
    if (name == QStringLiteral("bell")) {
        return StringMode::Bell;
    }

    return StringMode::Ribbon;
}

bool StringSettings::isUsable() const {
    return count >= 1 && count <= 6 && waves > 0.0 && amplitude > 0.0 && maxHeight > 0.0 &&
           releaseMs > 0 && spreadMs >= 0 && smoothness >= 0.0 && smoothness <= 1.0 &&
           flow >= 0.0;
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

qreal bellAt(qreal along, qreal waves, qreal phase, const QList<qreal>& outline) {
    if (outline.size() < 2) {
        return 0.0;
    }

    const qreal place = std::clamp<qreal>(along, 0.0, 1.0);

    // From the middle outwards, the same either side.
    const qreal out = std::abs(2.0 * place - 1.0) * (outline.size() - 1);
    const int below = std::min(static_cast<int>(out), static_cast<int>(outline.size()) - 2);
    qreal between = out - below;

    // Eased between the points, so the outline has no corners for the wave
    // to catch on.
    between = between * between * (3.0 - 2.0 * between);
    const qreal height = outline.at(below) * (1.0 - between) + outline.at(below + 1) * between;

    return height * std::cos(2.0 * std::numbers::pi * waves * (place - 0.5) - phase);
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

    m_bands.clear();
    m_bandHistory.clear();
    m_bandCarriedMs = 0.0;
    m_loudest = 0.0;
    m_outline.clear();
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

    if (m_settings.mode == StringMode::Bell) {
        advanceBell(frame, active, elapsedMs);
        return;
    }

    if (!m_outline.isEmpty()) {
        // Out of the bell: what it had is nothing the other modes draw.
        m_bands.clear();
        m_bandHistory.clear();
        m_outline.clear();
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

qreal WaveStrings::bandAgo(qreal ms, qreal band) const {
    if (m_bandHistory.isEmpty()) {
        return 0.0;
    }

    const auto at = [this, band](int step) {
        const QList<qreal>& bands =
            m_bandHistory.at(std::clamp(step, 0, static_cast<int>(m_bandHistory.size()) - 1));
        if (bands.isEmpty()) {
            return 0.0;
        }

        const int below = std::clamp(static_cast<int>(band), 0, static_cast<int>(bands.size()) - 1);
        const int above = std::min(below + 1, static_cast<int>(bands.size()) - 1);
        const qreal between = std::clamp<qreal>(band - below, 0.0, 1.0);
        return bands.at(below) * (1.0 - between) + bands.at(above) * between;
    };

    // Between the two moments kept either side of then, so a spread that
    // is not a whole number of steps does not move in steps.
    const qreal steps = std::max<qreal>(0.0, ms) / kBandStepMs;
    const int before = static_cast<int>(steps);
    const qreal between = steps - before;
    return at(before) * (1.0 - between) + at(before + 1) * between;
}

void WaveStrings::advanceBell(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    const int count = static_cast<int>(frame.bins.size());

    if (count < 2 && m_bands.isEmpty()) {
        // Nothing to listen to and nothing left from before: a flat line.
        m_outline = QList<qreal>(kBellPoints, 0.0);
        return;
    }

    if (count >= 2 && m_bands.size() != count) {
        m_bands = QList<qreal>(count, 0.0);
        m_bandHistory.clear();
    }

    // Every band followed the way the strings follow a level: fast up, and
    // down as slowly as the theme asks. Silence lets every band go.
    qreal loudestNow = 0.0;
    for (int band = 0; band < m_bands.size(); ++band) {
        const qreal heard =
            active && band < count ? std::clamp<qreal>(frame.bins.at(band), 0.0, 1.0) : 0.0;
        const bool rising = heard > m_bands.at(band);
        qreal& held = m_bands[band];
        held = towards(held, heard, rising ? kBellAttackMs : m_settings.releaseMs, elapsedMs);
        if (!rising && held < kStill) {
            held = 0.0;
        }
        loudestNow = std::max(loudestNow, held);
    }

    // Measured against the loudest of late, so a quiet song and a loud one
    // both reach the top, and forgotten slowly, so one loud moment does not
    // flatten everything after it.
    const qreal forgets = std::exp(-elapsedMs / kForgetLoudestMs);
    m_loudest = std::max({loudestNow, m_loudest * forgets, kQuietestLoudest});

    m_bandCarriedMs += elapsedMs;
    if (m_bandHistory.isEmpty()) {
        m_bandHistory.prepend(m_bands);
        m_bandCarriedMs = 0.0;
    }
    while (m_bandCarriedMs >= kBandStepMs) {
        m_bandCarriedMs -= kBandStepMs;
        m_bandHistory.prepend(m_bands);
    }
    // The newest moment is now, whatever step it falls between.
    m_bandHistory[0] = m_bands;
    const int kept = kBandHistoryMs / kBandStepMs + 2;
    while (m_bandHistory.size() > kept) {
        m_bandHistory.removeLast();
    }

    // The outline as the bands have it: the bass in the middle, the treble
    // at the ends, and the ends hearing a moment later.
    const int points = kBellPoints;
    QList<qreal> heard(points, 0.0);
    const qreal lastBand = std::max(0, static_cast<int>(m_bands.size()) - 1);
    for (int point = 0; point < points; ++point) {
        const qreal out = static_cast<qreal>(point) / (points - 1);
        const qreal value = bandAgo(m_settings.spreadMs * out, out * lastBand) / m_loudest;
        heard[point] = std::clamp<qreal>(value, 0.0, 1.0);
    }

    // Held to one smooth hump as far as the theme asks: blurred along the
    // line, then made to fall from the middle outwards, so one band louder
    // than its neighbours does not make one crest jump out of the pattern.
    const qreal smooth = std::clamp<qreal>(m_settings.smoothness, 0.0, 1.0);
    QList<qreal> shaped = heard;
    if (smooth > 0.0) {
        const qreal sigma = std::max<qreal>(0.5, smooth * points * 0.07);
        const int reach = static_cast<int>(std::ceil(sigma * 3.0));
        QList<qreal> blurred(points, 0.0);
        for (int point = 0; point < points; ++point) {
            qreal sum = 0.0;
            qreal weights = 0.0;
            for (int offset = -reach; offset <= reach; ++offset) {
                const int other = point + offset;
                if (other < 0 || other >= points) {
                    continue;
                }
                const qreal weight = std::exp(-(offset * offset) / (2.0 * sigma * sigma));
                sum += heard.at(other) * weight;
                weights += weight;
            }
            blurred[point] = weights > 0.0 ? sum / weights : 0.0;
        }

        qreal falling = blurred.at(0);
        for (int point = 0; point < points; ++point) {
            falling = std::min(falling, blurred.at(point));
            const qreal hump = falling * 0.85 + blurred.at(point) * 0.15;
            shaped[point] = heard.at(point) * (1.0 - smooth) + hump * smooth;
        }
    }

    // Eased in time as well: a hump that grows and settles rather than one
    // that is redrawn each frame. Quicker going up than coming down.
    if (m_outline.size() != points) {
        m_outline = QList<qreal>(points, 0.0);
    }
    const int easeMs = 6 + static_cast<int>(30.0 * smooth);
    for (int point = 0; point < points; ++point) {
        const qreal out = static_cast<qreal>(point) / (points - 1);
        const qreal wanted = shaped.at(point) * (1.0 - std::pow(out, kBellEndPower));
        qreal& held = m_outline[point];
        held = towards(held, wanted, wanted > held ? easeMs / 3 : easeMs, elapsedMs);
        if (held < kStill && wanted < kStill) {
            held = 0.0;
        }
    }
    m_outline[points - 1] = 0.0;

    const qreal seconds = elapsedMs / 1000.0;
    m_carrier = std::fmod(m_carrier + 2.0 * std::numbers::pi * m_settings.flow * seconds,
                          2.0 * std::numbers::pi);
}

const QList<qreal>& WaveStrings::outline() const {
    return m_outline;
}

qreal WaveStrings::carrierPhase() const {
    return m_carrier;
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

    if (m_settings.mode == StringMode::Bell) {
        // The outline is the level; this is only how tall a full one is.
        return std::min(m_settings.amplitude, m_settings.maxHeight);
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
    if (m_settings.mode == StringMode::Bell) {
        return amplitudeOf(string) * bellAt(along, m_settings.waves, m_carrier, m_outline);
    }

    return amplitudeOf(string) * waveAt(along, m_settings.waves, m_phaseOne, m_phaseTwo);
}

qreal WaveStrings::energyOf(int string) const {
    if (string < 0 || string >= m_settings.count) {
        return 0.0;
    }

    if (m_settings.mode == StringMode::Bell) {
        return m_outline.isEmpty() ? 0.0 : std::clamp<qreal>(m_outline.at(0), 0.0, 1.0);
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
    if (m_settings.mode == StringMode::Bell) {
        for (const qreal band : m_bands) {
            if (band > 0.0) {
                return false;
            }
        }
        for (const qreal height : m_outline) {
            if (height > 0.0) {
                return false;
            }
        }
        return true;
    }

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
