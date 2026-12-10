#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace lw::style {

// What a reaction listens to.
//
// Five things the music is doing and one of its bands, which between them
// cover what anybody wants to bind to: a kick drum, a voice, a cymbal, the
// beat itself, where the bar has got to, and one bar of a spectrum.
enum class ReactionSource {
    Bass,
    Mid,
    Treble,
    Beat,
    TempoPhase,
    Bin,

    // One drum each, where the source tells them apart; nothing where not.
    Kick,
    Snare,
    HiHat,
};

// How the reaction is shaped on its way to the property.
enum class ReactionCurve {
    // Straight through: twice the bass is twice the effect.
    Linear,

    // Eased at both ends, so a property that is barely moving does not
    // twitch and one at full stretch settles rather than slams.
    Smooth,
};

// One property, following one thing the music does.
//
// Everything a reaction can be is here, and it is deliberately little: a
// source, how much, how quickly it rises, how slowly it falls and which of
// two shapes. Anything more elaborate is two reactions on the same property,
// which add up.
struct Reaction {
    // The property it drives, by the name the schema gives it. A reaction
    // naming a property that does not exist is kept and does nothing, the
    // same way an unknown property in a theme file is.
    QString property;

    ReactionSource source = ReactionSource::Bass;

    // Which band, when the source is one. Out of range reads as nothing.
    int bin = 0;

    // What is added to the property at full strength. Negative is the same
    // reaction the other way round, which is how something shrinks on the
    // beat rather than growing.
    qreal amount = 0.0;

    // How quickly it reaches the music on the way up, and how slowly it
    // lets go on the way down. Milliseconds to most of the way there.
    int attackMs = 40;
    int releaseMs = 280;

    ReactionCurve curve = ReactionCurve::Smooth;

    bool operator==(const Reaction& other) const = default;
};

// The names a saved document and the editor use. Spelled out rather than
// numbered, so a theme file says "bass" and a reaction added in a later
// version does not shift what the older ones mean.
[[nodiscard]] QString nameOfSource(ReactionSource source);
[[nodiscard]] ReactionSource sourceFromName(const QString& name, bool* known = nullptr);
[[nodiscard]] const QStringList& reactionSourceNames();

[[nodiscard]] QString nameOfCurve(ReactionCurve curve);
[[nodiscard]] ReactionCurve curveFromName(const QString& name, bool* known = nullptr);
[[nodiscard]] const QStringList& reactionCurveNames();

// How many bands a reaction may name. The analysis offers as many as it is
// asked for; this is what a document is allowed to refer to.
inline constexpr int kMaximumBin = 127;

}  // namespace lw::style
