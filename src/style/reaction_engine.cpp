#include "style/reaction_engine.h"

#include "style/property_schema.h"

#include <algorithm>
#include <cmath>

namespace lw::style {
namespace {

// What an envelope of no length does: arrive at once. A reaction asking for
// no attack is asking for exactly that.
constexpr qreal kInstant = 1.0;

// Below this an envelope is at rest. It keeps a property that is still
// being written to from being written to for ever.
constexpr qreal kAtRest = 1e-4;

[[nodiscard]] qreal smoothed(qreal value) {
    const qreal held = std::clamp<qreal>(value, 0.0, 1.0);

    // Eased at both ends. A property barely moving does not twitch, and one
    // at full stretch settles rather than slams.
    return held * held * (3.0 - 2.0 * held);
}

// How much of the way to the music one step takes.
//
// Expressed as a time to most of the way there rather than a fraction per
// step, so the same reaction behaves the same whether it is being advanced
// ninety times a second or sixty.
[[nodiscard]] qreal stepTowards(int milliseconds, int elapsedMs) {
    if (milliseconds <= 0) {
        return kInstant;
    }

    return std::clamp<qreal>(
        1.0 - std::exp(-static_cast<double>(elapsedMs) / milliseconds), 0.0, 1.0);
}

}  // namespace

void ReactionEngine::setDocument(const StyleDocument& document) {
    m_document = document;
}

const StyleDocument& ReactionEngine::document() const {
    return m_document;
}

void ReactionEngine::reset() {
    m_envelopes.clear();
}

qreal ReactionEngine::valueOf(const core::RhythmFrame& frame, const Reaction& reaction) {
    switch (reaction.source) {
    case ReactionSource::Bass:
        return frame.bass;
    case ReactionSource::Mid:
        return frame.mid;
    case ReactionSource::Treble:
        return frame.treble;
    case ReactionSource::Beat:
        return frame.beatStrength;
    case ReactionSource::TempoPhase:
        return frame.tempoPhase;
    case ReactionSource::Kick:
        return frame.kick;
    case ReactionSource::Snare:
        return frame.snare;
    case ReactionSource::HiHat:
        return frame.hat;
    case ReactionSource::Bin:
        // A band nobody is measuring reads as nothing, which is what a
        // scene made for sixty-four bands does on a machine analysing
        // thirty-two.
        return reaction.bin >= 0 && reaction.bin < frame.bins.size() ? frame.bins.at(reaction.bin)
                                                                     : 0.0;
    }

    return 0.0;
}

void ReactionEngine::advance(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    for (const StyleLayer& layer : m_document.layers()) {
        for (int index = 0; index < layer.reactions.size(); ++index) {
            const Reaction& reaction = layer.reactions.at(index);
            const QString key = keyOf(layer.id, index);

            // Silence when nothing is listening, whatever the last frame
            // said. Everything then lets go at its own release, which is
            // what makes a scene settle rather than stop dead.
            const qreal target =
                active ? std::clamp<qreal>(valueOf(frame, reaction), 0.0, 1.0) : 0.0;

            const qreal held = m_envelopes.value(key, 0.0);
            const bool rising = target > held;
            const qreal step =
                stepTowards(rising ? reaction.attackMs : reaction.releaseMs, elapsedMs);

            qreal moved = held + (target - held) * step;
            if (!rising && moved < kAtRest) {
                moved = 0.0;
            }

            m_envelopes.insert(key, moved);
        }
    }
}

QVariantMap ReactionEngine::resolved(const QString& layerId) const {
    QVariantMap values = m_document.resolved(layerId);
    if (values.isEmpty()) {
        return values;
    }

    const StyleLayer* layer = nullptr;
    for (const StyleLayer& each : m_document.layers()) {
        if (each.id == layerId) {
            layer = &each;
            break;
        }
    }

    if (layer == nullptr) {
        return values;
    }

    const LayerSchema* schema = styleSchema().layer(layer->type);
    if (schema == nullptr) {
        return values;
    }

    for (int index = 0; index < layer->reactions.size(); ++index) {
        const Reaction& reaction = layer->reactions.at(index);

        const PropertySpec* spec = schema->property(reaction.property);
        if (spec == nullptr || !spec->isNumeric()) {
            // A reaction on a property this element does not have, or on
            // one that is not a number. Kept in the document, ignored here.
            continue;
        }

        const qreal envelope = m_envelopes.value(keyOf(layerId, index), 0.0);
        const qreal shaped =
            reaction.curve == ReactionCurve::Smooth ? smoothed(envelope) : envelope;

        const qreal base = values.value(reaction.property).toDouble();
        const qreal moved =
            std::clamp<qreal>(base + reaction.amount * shaped, spec->minimum, spec->maximum);

        // Put back as the property's own type, so an integer stays one.
        values.insert(reaction.property,
                      spec->type == PropertyType::Int ? QVariant(static_cast<int>(qRound(moved)))
                                                      : QVariant(moved));
    }

    return values;
}

bool ReactionEngine::atRest() const {
    for (auto envelope = m_envelopes.constBegin(); envelope != m_envelopes.constEnd(); ++envelope) {
        if (envelope.value() != 0.0) {
            return false;
        }
    }

    return true;
}

qreal ReactionEngine::envelopeOf(const QString& layerId, int index) const {
    return m_envelopes.value(keyOf(layerId, index), 0.0);
}

QString ReactionEngine::keyOf(const QString& layerId, int index) {
    return layerId + QLatin1Char('#') + QString::number(index);
}

}  // namespace lw::style
