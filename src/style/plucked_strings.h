#pragma once

#include "core/i_rhythm_source.h"

#include <QList>
#include <QtGlobal>

namespace lw::style {

// How a set of strings behaves.
//
// The numbers a user can reach are here; everything else about the way a
// string moves is physics and is not anybody's setting.
struct StringSettings {
    // Three is a tidy group and six is as many as reads as a group rather
    // than a texture.
    int count = 3;

    // How easily a band plucks its string. One is the default; higher
    // plucks on quieter changes.
    qreal sensitivity = 1.0;

    // How long a pluck takes to die away.
    int decayMs = 900;

    // The furthest the middle of a string travels, as a fraction of the
    // screen's height. Small on purpose: a string that swings is a rope.
    qreal amplitude = 0.025;

    // How much the band's steady level moves the string between plucks.
    // Barely anything, or it stops reading as a struck string.
    qreal shimmer = 0.12;

    [[nodiscard]] bool isUsable() const;
};

// Strings that are straight until something plucks them.
//
// A string is held at both ends, so what it can do is a sum of standing
// waves: the whole length swinging once, then in halves, then in thirds.
// Each of those has its own pitch and its own weight, and the weights
// depend on where along the string it was plucked. That is the whole of it,
// and it is why a plucked string looks nothing like a travelling wave.
//
// What plucks a string is a jump in the band it listens to, not the level
// itself. A loud steady note leaves it almost still, which is what a real
// string does.
//
// There is no drawing here and no clock of its own: it is moved on by
// whoever is drawing it, by however long has passed.
class PluckedStrings {
public:
    // How many standing waves each string is made of. Three is enough for
    // the shape to stop looking like a single arch.
    static constexpr int kHarmonics = 3;

    // What a pixel is: the height of the screen the swing was judged on.
    // Used only to know when a string has stopped moving, which is a
    // question about what can be seen rather than about the numbers.
    static constexpr qreal kReferenceHeight = 1080.0;

    // Under this much of a pixel, a string is straight. Carrying on past
    // that is arithmetic nobody can see.
    static constexpr qreal kStillnessPx = 0.08;

    // The slowest string's first mode, in wobbles a second. Far below a
    // real string, which would be a blur; fast enough to read as a string
    // rather than a wave.
    static constexpr qreal kLowestHz = 2.6;

    PluckedStrings() = default;

    void configure(const StringSettings& settings);
    [[nodiscard]] StringSettings settings() const;

    // Everything back to still.
    void reset();

    // Moves the strings on. An inactive source is silence: nothing plucks
    // anything and whatever is ringing dies away.
    void advance(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // How far the string is from straight at that point along it, from the
    // left end at zero to the right end at one. A fraction of the screen's
    // height, and zero at both ends whatever is happening.
    [[nodiscard]] qreal displacementAt(int string, qreal along) const;

    // True while every string is straight and nothing is feeding them, so
    // that whoever is driving this knows there is nothing left to draw.
    [[nodiscard]] bool isAtRest() const;

    // How much is ringing in that string, from nothing to full. What a glow
    // follows, so that a struck string brightens and fades back.
    [[nodiscard]] qreal energyOf(int string) const;

    // The weights and phases of one string's standing waves, for whoever
    // draws the curve rather than asking for it point by point. The weights
    // are what displacementAt is made of, in the same units: a fraction of
    // the screen's height, with the shimmer already in the first of them.
    [[nodiscard]] QList<qreal> amplitudesOf(int string) const;
    [[nodiscard]] QList<qreal> phasesOf(int string) const;

    // Plucks a string as a band would. Used by the test, and by nothing
    // else: a string is plucked by the music.
    void pluck(int string, qreal strength, qreal where);

private:
    struct String {
        // One per standing wave.
        qreal amplitude[kHarmonics] = {0.0, 0.0, 0.0};
        qreal phase[kHarmonics] = {0.0, 0.0, 0.0};

        // What the band was doing, to recognise a jump in it.
        qreal level = 0.0;
        qreal smoothed = 0.0;

        // How long since this string was last plucked, so that one hit is
        // not heard as several.
        qreal sinceMs = 0.0;
    };

    // What the level alone is doing to the string, which rides on the
    // first standing wave so that the ends stay still.
    [[nodiscard]] qreal shimmerOf(const String& string) const;

    [[nodiscard]] qreal bandOf(const core::RhythmFrame& frame, int string) const;
    [[nodiscard]] qreal firstModeOf(int string) const;

    StringSettings m_settings;
    QList<String> m_strings;
};

}  // namespace lw::style
