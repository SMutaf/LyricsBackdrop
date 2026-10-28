#pragma once

#include "core/i_rhythm_source.h"
#include "style/reaction.h"
#include "style/style_document.h"

#include <QHash>
#include <QString>
#include <QVariantMap>
#include <QtGlobal>

namespace lw::style {

// What the scene looks like this instant.
//
// A document says what a shape is; a reaction says what the music does to
// it. This holds the part in between: how far each reacting property has
// been carried, right now, and how fast it is being carried there.
//
// It is the one thing in this module that remembers anything. A property
// with an attack and a release is a property whose value depends on what it
// was a moment ago, and that memory has to live somewhere that is not the
// document: the document is what the user made, and this is what the music
// is doing to it.
//
// Nothing here draws, and nothing here knows where the music comes from.
class ReactionEngine {
public:
    ReactionEngine() = default;

    // The scene being reacted to. Envelopes for reactions that are still
    // there are kept, so adding an element does not make the others jump.
    void setDocument(const StyleDocument& document);
    [[nodiscard]] const StyleDocument& document() const;

    // Moves every envelope on by that much, towards what the music is doing
    // now. An inactive source is silence, whatever its last frame said: a
    // stream that stopped must let everything settle rather than freeze it.
    void advance(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // Everything back to nothing, at once rather than over time. For a
    // scene that was just swapped out.
    void reset();

    // One element's properties with the music applied, ready to draw.
    [[nodiscard]] QVariantMap resolved(const QString& layerId) const;

    // How far one reaction has been carried, from nothing to full. For the
    // test that has to say what an attack and a release actually did.
    [[nodiscard]] qreal envelopeOf(const QString& layerId, int index) const;

    // True when nothing is being carried anywhere. What says that a scene
    // has finished settling and nothing need be drawn again until the music
    // comes back.
    [[nodiscard]] bool atRest() const;

    // What one source reads this instant, as a reaction sees it.
    [[nodiscard]] static qreal valueOf(const core::RhythmFrame& frame, const Reaction& reaction);

private:
    [[nodiscard]] static QString keyOf(const QString& layerId, int index);

    StyleDocument m_document;

    // Keyed by element and reaction, so a reaction removed from the middle
    // of a list does not hand its envelope to the one that took its place.
    QHash<QString, qreal> m_envelopes;
};

}  // namespace lw::style
