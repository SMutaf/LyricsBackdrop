#include "style/reaction.h"

namespace lw::style {
namespace {

const QStringList& sourceNames() {
    static const QStringList names = {
        QStringLiteral("bass"),
        QStringLiteral("mid"),
        QStringLiteral("treble"),
        QStringLiteral("beat"),
        QStringLiteral("tempoPhase"),
        QStringLiteral("bin"),
        QStringLiteral("kick"),
        QStringLiteral("snare"),
        QStringLiteral("hihat"),
    };
    return names;
}

const QStringList& curveNames() {
    static const QStringList names = {
        QStringLiteral("linear"),
        QStringLiteral("smooth"),
    };
    return names;
}

}  // namespace

QString nameOfSource(ReactionSource source) {
    const int index = static_cast<int>(source);
    return index >= 0 && index < sourceNames().size() ? sourceNames().at(index)
                                                      : sourceNames().first();
}

ReactionSource sourceFromName(const QString& name, bool* known) {
    const int index = sourceNames().indexOf(name);

    if (known != nullptr) {
        *known = index >= 0;
    }

    // Anything unrecognised reads as the bass, which is the one most things
    // are bound to and the one a reader of a broken file would expect.
    return index >= 0 ? static_cast<ReactionSource>(index) : ReactionSource::Bass;
}

const QStringList& reactionSourceNames() {
    return sourceNames();
}

QString nameOfCurve(ReactionCurve curve) {
    const int index = static_cast<int>(curve);
    return index >= 0 && index < curveNames().size() ? curveNames().at(index)
                                                     : curveNames().first();
}

ReactionCurve curveFromName(const QString& name, bool* known) {
    const int index = curveNames().indexOf(name);

    if (known != nullptr) {
        *known = index >= 0;
    }

    return index >= 0 ? static_cast<ReactionCurve>(index) : ReactionCurve::Smooth;
}

const QStringList& reactionCurveNames() {
    return curveNames();
}

}  // namespace lw::style
