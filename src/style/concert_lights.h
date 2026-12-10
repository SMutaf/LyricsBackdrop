#pragma once

#include "core/i_rhythm_source.h"
#include "style/drum_hits.h"

#include <QColor>
#include <QList>
#include <QString>
#include <QtGlobal>

#include <array>

namespace lw::style {

// Where the lights take their colours from.
//
// Auto is the one that listens: a calm passage is lit in blues and violets
// and an energetic one in ambers, reds and magentas, which is roughly what
// a lighting desk does over a set without anybody telling it to. The other
// three are for somebody who wants the desktop one colour whatever plays.
enum class LightPalette {
    Auto,
    Cool,
    Warm,
    Mono,
};

[[nodiscard]] QString nameOfLightPalette(LightPalette palette);
[[nodiscard]] LightPalette lightPaletteFromName(const QString& name);

// How a rig behaves.
struct LightSettings {
    // How many moving heads hang over the desktop. A handful: a stage has
    // dozens, but a stage is not something to read a file name across.
    int beams = 4;

    // How fast they sweep while nothing in particular is happening, as a
    // share of a speed somebody would call slow.
    qreal sweepSpeed = 1.0;

    // Whether a drop may flash, and how hard. Never past a ceiling of our
    // own whatever this says, and never more often than three times a
    // second whatever the music does.
    bool flashes = true;
    qreal flashStrength = 0.5;

    LightPalette palette = LightPalette::Auto;

    // The one colour, for the palette that has one.
    QColor monoColor{QStringLiteral("#8fb8ff")};

    // A soft pool of light where the words are.
    bool followSpot = true;

    [[nodiscard]] bool isUsable() const;
};

// A concert rig seen through haze: a few moving heads, a wash of colour from
// below, a follow-spot on the words, and a blinder kept for the drops.
//
// Nothing here is drawn. What is worked out is where each head is aimed,
// how brightly it burns and in what colour, how far the haze has drifted,
// and how much of the wash, the spot and the blinder are up -- a few dozen
// numbers, handed to a shader that lights every pixel from them.
//
// The heads are moved the way a lighting operator moves them rather than
// the way an oscilloscope would: a slow sweep that never stops, a snap to
// a new aim on a beat that is eased rather than teleported, a sweep that
// hurries as a build-up climbs, and on a drop all of them brought in onto
// one point and then thrown open together. A beat has to be seen in the
// frame it is heard, so everything that answers one rises in that frame
// and only the way back down is smoothed.
//
// There is no drawing here and no clock of its own: it is moved on by
// whoever is drawing it, by however long has passed.
class ConcertLights {
public:
    // The most heads a rig is ever asked for, which is what bounds what the
    // shader is handed.
    static constexpr int kMostBeams = 8;

    // How many numbers describe one head, in the list handed to the view:
    // where it hangs across and down, where it is aimed, how bright it is,
    // and its colour as three.
    static constexpr int kNumbersPerBeam = 7;

    // --- the safety rules, which no setting reaches past -----------------

    // The blinder's brightness at its very brightest, before the overall
    // cap and the opacity take anything off. Well short of white: this is
    // somebody's desktop, and a flash that blanks it is a flash that hides
    // what they were looking at.
    static constexpr qreal kFlashCeiling = 0.42;

    // At most three flashes in any second, whatever the music asks for.
    //
    // This is the photosensitive seizure guideline (WCAG 2.3.1, "three
    // flashes or below threshold"), and it is enforced as a minimum gap
    // between one flash starting and the next: a third of a second, rounded
    // up, which can never fit a fourth into a second however the beats
    // fall.
    static constexpr int kFlashApartMs = 334;

    // How long a flash takes to die away. Short enough that it is fully
    // gone well before the next one is allowed: two flashes that run into
    // each other are one long flicker, which is worse rather than better.
    static constexpr int kFlashFallsMs = 160;

    // How many flashes one drop may have at most, after the hit itself.
    // A blinder is a moment, not a strobe running for a chorus.
    static constexpr int kFlashesPerDrop = 3;

    // --- how the rig moves ------------------------------------------------

    // How far one head sweeps either side of where it hangs, in radians,
    // and how fast at a sweep speed of one, in turns a second.
    static constexpr qreal kSweepReach = 0.42;
    static constexpr qreal kSweepTurnsPerSecond = 0.06;

    // How much faster a build-up pushes the sweep, at its height.
    static constexpr qreal kBuildUpHurries = 2.6;

    // How far a beat may throw a head from its sweep, in radians, and how
    // long the head takes to get there. A quarter of a second or so is a
    // moving head with a motor in it; anything faster reads as a cut.
    static constexpr qreal kSnapReach = 0.32;
    static constexpr int kSnapMs = 260;

    // How a beat lights the heads it moved, and how quickly that goes.
    static constexpr int kKickFallsMs = 380;

    // A hi-hat's shimmer is gone almost as soon as it is seen.
    static constexpr int kHatFallsMs = 110;

    // How quickly the rig answers the bottom of the sound, which is what
    // the wash breathes with. Up in the frame it is heard.
    static constexpr int kWashFallsMs = 650;

    // How long a drop takes to let go: the heads gathered onto one point,
    // then thrown open, then back to sweeping.
    static constexpr int kGatherForMs = 420;
    static constexpr int kFanForMs = 1500;
    static constexpr int kDropFallsMs = 2600;

    // How long the colour takes to follow the song's character. Slow: a
    // lighting desk moves its palette over phrases, not over beats.
    static constexpr int kPaletteMs = 2800;

    // How long the rig takes to come up when the music starts, and to go
    // down to its idle when it stops. Down more slowly than up: a pause
    // should look like the house lights being taken down, not a fuse.
    static constexpr int kComesUpMs = 450;
    static constexpr int kGoesDownMs = 1800;

    // What is left of the rig with nothing playing: one head, low, drifting
    // slowly, and a little of the spot on the words.
    static constexpr qreal kIdleLevel = 0.22;
    static constexpr qreal kIdleSweep = 0.35;
    static constexpr qreal kIdleSpot = 0.3;

    // How fast the haze drifts at rest, and how much faster the middle of
    // the sound can push it.
    static constexpr qreal kHazePerSecond = 0.035;
    static constexpr qreal kHazeFromMusic = 0.05;

    ConcertLights();

    void configure(const LightSettings& settings);
    [[nodiscard]] LightSettings settings() const;

    // Everything back to the house lights.
    void reset();

    // Moves it on. An inactive source is silence: the rig goes down to its
    // idle and settles there.
    void advance(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // How many heads there are.
    [[nodiscard]] int beamCount() const;

    // Where a head hangs, as shares of the screen across and down. Most of
    // them hang along the top, just above it; with six or more, the two at
    // the ends hang off the sides instead and point in.
    [[nodiscard]] qreal originX(int beam) const;
    [[nodiscard]] qreal originY(int beam) const;

    // Where it is aimed, in radians from straight down, positive towards
    // the right of the screen. Before the drop's gathering is applied: that
    // depends on the shape of the screen, which is the view's to know.
    [[nodiscard]] qreal aim(int beam) const;

    // How brightly it burns, from nothing to a little over one on a beat.
    [[nodiscard]] qreal level(int beam) const;

    [[nodiscard]] QColor beamColor(int beam) const;

    // Every head as one flat list, kNumbersPerBeam to a head, which is the
    // form the view takes it in: eight heads sixty times a second is no
    // place for a map apiece.
    [[nodiscard]] QList<qreal> beamList() const;

    // How far the heads are drawn onto one point by a drop, from nothing to
    // one, and below nothing when they are being thrown open after it.
    [[nodiscard]] qreal gather() const;

    // The wash from below: how much of it is up, before the setting that
    // says how much wash somebody wants, and in what colour.
    [[nodiscard]] qreal wash() const;
    [[nodiscard]] QColor washColor() const;

    // The follow-spot, and its colour: a warm white, tinted a little
    // towards whatever the rig is doing.
    [[nodiscard]] qreal spot() const;
    [[nodiscard]] QColor spotColor() const;

    // The blinder, already held under its ceiling. Nothing at all unless
    // flashes are on.
    [[nodiscard]] qreal flash() const;

    // How many flashes have started since the rig was made, for a test to
    // count against the clock.
    [[nodiscard]] int flashesStarted() const;

    // How far the haze has drifted. What its noise is sampled at, so the
    // smoke keeps moving while the music holds still.
    [[nodiscard]] qreal hazeTravelled() const;

    // How warm the palette is, from all blue to all amber.
    [[nodiscard]] qreal warmth() const;

    // How much of the rig is up, from the idle at nothing to a song
    // playing at one.
    [[nodiscard]] qreal presence() const;

    // True while the rig is at its idle and nothing is feeding it, with
    // every head where it was going. A rig is never quite still while a
    // song is on, so this asks whether the music has let go of it.
    [[nodiscard]] bool isAtRest() const;

private:
    struct Head {
        // Where the beat threw it, and where it is on its way there. The
        // motion is a spring rather than a fade, so it arrives the way a
        // motor would: quickly, slowing, and without overshooting.
        qreal snapTo = 0.0;
        qreal snap = 0.0;
        qreal snapSpeed = 0.0;

        // How brightly the last beat lit it.
        qreal kick = 0.0;
    };

    [[nodiscard]] qreal sweepOf(int beam) const;
    [[nodiscard]] qreal homeOf(int beam) const;
    [[nodiscard]] qreal paletteWarmth() const;
    [[nodiscard]] QColor colourAt(qreal slot, qreal saturation) const;
    [[nodiscard]] qreal nextRandom();
    void throwHeads(qreal strength);

    LightSettings m_settings;

    std::array<Head, kMostBeams> m_heads{};

    qreal m_sweep = 0.0;
    qreal m_low = 0.0;
    qreal m_middle = 0.0;
    qreal m_beat = 0.0;

    // The drums, told apart: the kick throws the heads, the snare punches
    // the wash from below, the hi-hat is a shimmer across every head.
    DrumHits m_drums;
    qreal m_snare = 0.0;
    qreal m_hat = 0.0;
    qreal m_lastBeatHeard = 0.0;

    qreal m_intensity = 0.0;
    qreal m_character = 0.0;
    qreal m_buildUp = 0.0;
    qreal m_warmth = 0.0;
    qreal m_presence = 0.0;
    qreal m_spot = kIdleSpot;

    qreal m_drop = 0.0;
    qreal m_lastDropHeard = 0.0;
    qreal m_sinceDropMs = -1.0;

    qreal m_gather = 0.0;
    qreal m_gatherSpeed = 0.0;

    qreal m_flash = 0.0;
    qreal m_sinceFlashMs = kFlashApartMs;
    int m_flashesThisDrop = 0;
    int m_flashesStarted = 0;

    qreal m_haze = 0.0;

    int m_nextHead = 0;
    quint32 m_random = 0x9e3779b9U;

    bool m_fed = false;
};

}  // namespace lw::style
