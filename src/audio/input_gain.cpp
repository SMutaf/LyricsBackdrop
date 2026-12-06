#include "audio/input_gain.h"

#include <algorithm>
#include <cmath>

namespace lw::audio {
namespace {

// How long the quick reading is averaged over. Short enough to see a
// volume change arrive, long enough not to see every kick drum as one.
constexpr double kQuickOverMs = 220.0;

// And the shape, which is read over a little longer still: it is being
// asked whether the music changed, and one cymbal is not a change.
constexpr double kShapeOverMs = 600.0;

// How long the shape before a change is remembered for, to compare the
// shape after it against.
constexpr double kShapeWasOverMs = 2500.0;

[[nodiscard]] double followed(double held, double towards, double overMs, double byMs) {
    if (overMs <= 0.0) {
        return towards;
    }

    return towards + (held - towards) * std::exp(-byMs / overMs);
}

}  // namespace

bool InputGainSettings::isUsable() const {
    return target > 0.0 && mostGain >= 1.0 && silenceLevel >= 0.0 && risesOverMs > 0 &&
           settlesOverMs >= risesOverMs && afterAStepMs > 0 && afterAStepMs <= settlesOverMs &&
           stepFactor > 1.0 && stepHoldsForMs >= 0 && stepKeepsShapeWithin > 0.0;
}

void InputGain::configure(const InputGainSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    m_settings = settings;
}

InputGainSettings InputGain::settings() const {
    return m_settings;
}

void InputGain::reset() {
    m_reference = 0.0;
    m_quick = 0.0;
    m_heardAnything = false;
    m_shape = 0.0;
    m_shapeWas = 0.0;
    m_disagreedForMs = 0.0;
    m_hurrying = false;
    m_gain = 1.0;
}

double InputGain::gainFor(const float* samples, int count, double forMs) {
    if (!m_settings.enabled) {
        return 1.0;
    }

    if (samples == nullptr || count < 2 || forMs <= 0.0) {
        return m_gain;
    }

    double square = 0.0;
    double stepped = 0.0;

    for (int at = 0; at < count; ++at) {
        const double now = samples[at];
        square += now * now;

        if (at > 0) {
            const double change = now - samples[at - 1];
            stepped += change * change;
        }
    }

    const double level = std::sqrt(square / count);

    // How bright it is, in a number that multiplying every sample leaves
    // exactly alone. Both halves of the fraction scale by the square of
    // the gain, so the fraction does not move at all.
    const double shape = square > 1e-12 ? stepped / square : 0.0;

    m_quick = followed(m_quick, level, kQuickOverMs, forMs);
    m_shape = followed(m_shape, shape, kShapeOverMs, forMs);

    // Nothing worth hearing. The gain is left where it was rather than
    // wound up: between two songs there is nothing to normalise and
    // everything to amplify.
    if (m_quick < m_settings.silenceLevel) {
        m_disagreedForMs = 0.0;
        m_hurrying = false;
        return m_gain;
    }

    if (!m_heardAnything) {
        m_reference = m_quick;
        m_shapeWas = m_shape;
        m_heardAnything = true;
    }

    // Is this the volume knob, or is this the music?
    //
    // The level alone cannot say: a chorus arriving and somebody turning
    // the sound up are both a level that goes up and stays up. What tells
    // them apart is whether anything else changed. Scaling every sample
    // moves the level and nothing else; a chorus brings in drums.
    const double ratio = m_quick / std::max(m_reference, 1e-9);
    const bool levelMoved = ratio > m_settings.stepFactor || ratio < 1.0 / m_settings.stepFactor;

    const double shapeMoved = std::abs(m_shape - m_shapeWas) / std::max(m_shapeWas, 1e-6);
    const bool sameSound = shapeMoved < m_settings.stepKeepsShapeWithin;

    if (levelMoved && sameSound) {
        m_disagreedForMs += forMs;
    } else {
        m_disagreedForMs = 0.0;
    }

    // Once it has accepted a step it keeps hurrying until it has actually
    // arrived, rather than until the gap has merely shrunk back inside
    // what counts as a step. Letting go at the threshold leaves it two
    // thirds of the way there and the last third to a minute-long crawl,
    // which is a volume change that never quite finishes.
    const bool arrived = std::abs(ratio - 1.0) < 0.05;

    if (m_hurrying) {
        m_hurrying = !arrived;
    } else {
        m_hurrying = m_disagreedForMs >= m_settings.stepHoldsForMs;
    }

    // Up quickly, down slowly, unless it is sure it is a volume knob and
    // then either way at once.
    const double overMs = m_hurrying              ? m_settings.afterAStepMs
                          : m_quick > m_reference ? m_settings.risesOverMs
                                                  : m_settings.settlesOverMs;

    m_reference = followed(m_reference, m_quick, overMs, forMs);

    // What the sound was like before any of this, kept slowly so that the
    // comparison above is against the music of a moment ago rather than
    // against the music of right now.
    m_shapeWas = followed(m_shapeWas, m_shape, kShapeWasOverMs, forMs);

    m_gain = std::clamp(m_settings.target / std::max(m_reference, 1e-9),
                        1.0 / m_settings.mostGain,
                        m_settings.mostGain);

    return m_gain;
}

double InputGain::gain() const {
    return m_settings.enabled ? m_gain : 1.0;
}

double InputGain::heardLevel() const {
    return m_quick;
}

bool InputGain::isFollowingAStep() const {
    return m_hurrying;
}

}  // namespace lw::audio
