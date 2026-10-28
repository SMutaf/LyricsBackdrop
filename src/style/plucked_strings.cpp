#include "style/plucked_strings.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::style {
namespace {

// How much louder than its recent self a band has to get to count as a
// pluck. Anything smaller is the music breathing.
constexpr qreal kJumpToPluck = 0.08;

// Two plucks closer together than this are one hit heard twice.
constexpr qreal kShortestGapMs = 70.0;

// How quickly the level a jump is measured against follows the music.
constexpr qreal kLevelFollowMs = 220.0;

// As far as one string is allowed to be carrying. Without this, a fast
// rhythm adds energy faster than it decays and the string tears loose.
constexpr qreal kMostEnergy = 1.0;

// How much higher each string is tuned than the one below it.
constexpr qreal kStepPerString = 1.45;

[[nodiscard]] qreal followed(qreal held, qreal towards, qreal timeMs, int elapsedMs) {
    if (timeMs <= 0.0) {
        return towards;
    }

    const qreal step = 1.0 - std::exp(-static_cast<double>(elapsedMs) / timeMs);
    return held + (towards - held) * step;
}

// The smallest swing worth keeping: anything under a fraction of a pixel
// is straight, and a string that is straight has stopped.
[[nodiscard]] qreal stillness(const StringSettings& settings) {
    return PluckedStrings::kStillnessPx /
           (PluckedStrings::kReferenceHeight * std::max<qreal>(1e-4, settings.amplitude));
}

}  // namespace

bool StringSettings::isUsable() const {
    return count >= 1 && count <= 6 && decayMs > 0 && amplitude > 0.0;
}

void PluckedStrings::configure(const StringSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    const bool sameCount = settings.count == m_settings.count;
    m_settings = settings;

    if (!sameCount || m_strings.size() != settings.count) {
        m_strings.clear();
        m_strings.resize(settings.count);
    }
}

StringSettings PluckedStrings::settings() const {
    return m_settings;
}

void PluckedStrings::reset() {
    m_strings.clear();
    m_strings.resize(m_settings.count);
}

qreal PluckedStrings::bandOf(const core::RhythmFrame& frame, int string) const {
    // Three strings are the three bands anybody can name. More than three
    // and the bands between them come from the spectrum itself, so that
    // six strings are six different things rather than three pairs.
    if (m_settings.count <= 3) {
        switch (string) {
        case 0:
            return frame.treble;
        case 1:
            return frame.mid;
        default:
            return frame.bass;
        }
    }

    if (frame.bins.isEmpty()) {
        return 0.0;
    }

    // Spread across the spectrum, the top string at the top of it. The
    // bands are already log-spaced, so this is spread by ear rather than
    // by frequency.
    const qreal place = 1.0 - static_cast<qreal>(string) / std::max(1, m_settings.count - 1);
    const int bin = std::clamp(static_cast<int>(place * (frame.bins.size() - 1)),
                               0,
                               static_cast<int>(frame.bins.size()) - 1);
    return frame.bins.at(bin);
}

qreal PluckedStrings::firstModeOf(int string) const {
    // The lowest string is the slowest, and each one above it is tuned a
    // little higher, the way a set of strings is.
    const int fromBottom = std::max(0, m_settings.count - 1 - string);
    return kLowestHz * std::pow(kStepPerString, fromBottom);
}

void PluckedStrings::pluck(int string, qreal strength, qreal where) {
    if (string < 0 || string >= m_strings.size()) {
        return;
    }

    String& plucked = m_strings[string];
    const qreal place = std::clamp<qreal>(where, 0.05, 0.95);

    for (int harmonic = 1; harmonic <= kHarmonics; ++harmonic) {
        // What a plucked string actually holds: each standing wave gets
        // less of the energy the higher it is, and none at all if the
        // pluck landed on one of its still points.
        const qreal shape = std::sin(harmonic * std::numbers::pi * place) / (harmonic * harmonic);

        qreal& amplitude = plucked.amplitude[harmonic - 1];
        amplitude = std::clamp<qreal>(amplitude + strength * shape, -kMostEnergy, kMostEnergy);

        // Every mode starts from the same moment: that is what makes the
        // first swing the shape of the pluck rather than a wobble.
        plucked.phase[harmonic - 1] = 0.0;
    }

    plucked.sinceMs = 0.0;
}

void PluckedStrings::advance(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    if (m_strings.size() != m_settings.count) {
        reset();
    }

    const qreal seconds = elapsedMs / 1000.0;
    const qreal decay = std::exp(-seconds * 1000.0 / std::max(1, m_settings.decayMs));

    for (int index = 0; index < m_strings.size(); ++index) {
        String& string = m_strings[index];

        string.sinceMs += elapsedMs;

        // Silence when nothing is listening: a string nobody is playing
        // goes quiet rather than holding its last note.
        const qreal level = active ? std::clamp<qreal>(bandOf(frame, index), 0.0, 1.0) : 0.0;

        const qreal jump = level - string.smoothed;
        string.level = level;
        string.smoothed = followed(string.smoothed, level, kLevelFollowMs, elapsedMs);

        const qreal needed = kJumpToPluck / std::max<qreal>(0.2, m_settings.sensitivity);
        if (active && jump > needed && string.sinceMs >= kShortestGapMs) {
            // Where it was hit: harder hits land nearer the middle, which
            // is what makes a hard hit swing the whole string.
            const qreal strength = std::clamp<qreal>(jump * 2.2 * m_settings.sensitivity, 0.0, 1.0);
            pluck(index, strength, 0.5 - 0.22 * (1.0 - strength));
        }

        for (int harmonic = 1; harmonic <= kHarmonics; ++harmonic) {
            // Higher modes die away sooner, which is why a string sounds
            // and looks simpler the longer it rings.
            const qreal held = std::pow(decay, 1.0 + 0.35 * (harmonic - 1));
            string.amplitude[harmonic - 1] *= held;

            if (std::abs(string.amplitude[harmonic - 1]) < stillness(m_settings)) {
                string.amplitude[harmonic - 1] = 0.0;
            }

            const qreal hertz = firstModeOf(index) * harmonic;
            string.phase[harmonic - 1] += 2.0 * std::numbers::pi * hertz * seconds;

            if (string.phase[harmonic - 1] > 2.0 * std::numbers::pi * 1000.0) {
                // Kept small, so that a scene left running all day is as
                // accurate as one just opened.
                string.phase[harmonic - 1] =
                    std::fmod(string.phase[harmonic - 1], 2.0 * std::numbers::pi);
            }
        }
    }
}

bool PluckedStrings::isAtRest() const {
    const qreal straight = stillness(m_settings);

    for (const String& string : m_strings) {
        if (string.level * m_settings.shimmer > straight) {
            return false;
        }

        for (const qreal amplitude : string.amplitude) {
            if (std::abs(amplitude) > 0.0) {
                return false;
            }
        }
    }

    return true;
}

qreal PluckedStrings::shimmerOf(const String& string) const {
    // The band's steady level, barely, and riding on the first standing
    // wave so that the ends stay still: a string is held at both ends
    // whatever is happening.
    return string.level * m_settings.shimmer * 0.12;
}

qreal PluckedStrings::displacementAt(int string, qreal along) const {
    const QList<qreal> weights = amplitudesOf(string);
    if (weights.isEmpty()) {
        return 0.0;
    }

    const qreal place = std::clamp<qreal>(along, 0.0, 1.0);
    const String& held = m_strings.at(string);

    qreal sum = 0.0;
    for (int harmonic = 1; harmonic <= kHarmonics; ++harmonic) {
        sum += weights.at(harmonic - 1) * std::sin(harmonic * std::numbers::pi * place) *
               std::cos(held.phase[harmonic - 1]);
    }

    return sum;
}

qreal PluckedStrings::energyOf(int string) const {
    if (string < 0 || string >= m_strings.size()) {
        return 0.0;
    }

    const String& held = m_strings.at(string);

    qreal sum = 0.0;
    for (const qreal amplitude : held.amplitude) {
        sum += std::abs(amplitude);
    }

    return std::clamp<qreal>(sum, 0.0, 1.0);
}

QList<qreal> PluckedStrings::amplitudesOf(int string) const {
    if (string < 0 || string >= m_strings.size()) {
        return {};
    }

    const String& held = m_strings.at(string);

    // Turned into what is drawn here rather than wherever it is drawn, so
    // that the one answer serves a point asked for in C++ and a curve drawn
    // on the graphics card.
    const qreal scale = m_settings.amplitude;
    return {(held.amplitude[0] + shimmerOf(held)) * scale,
            held.amplitude[1] * scale,
            held.amplitude[2] * scale};
}

QList<qreal> PluckedStrings::phasesOf(int string) const {
    if (string < 0 || string >= m_strings.size()) {
        return {};
    }

    const String& held = m_strings.at(string);
    return {held.phase[0], held.phase[1], held.phase[2]};
}

}  // namespace lw::style
