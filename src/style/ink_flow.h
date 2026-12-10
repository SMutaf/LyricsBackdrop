#pragma once

#include "core/i_rhythm_source.h"
#include "style/drum_hits.h"

#include <QPointF>
#include <QString>
#include <QtGlobal>

namespace lw::style {

// How many filaments the ink is made of.
enum class InkQuality {
    Low,
    Medium,
    High,
};

[[nodiscard]] QString nameOfInkQuality(InkQuality quality);
[[nodiscard]] InkQuality inkQualityFromName(const QString& name);
[[nodiscard]] int particlesIn(InkQuality quality);

// Ink that turns light or dark with the wallpaper under it, light strands
// added to the wallpaper, dark ones laid over it, or dark ink on a sheet of
// paper of its own that hides the wallpaper altogether.
enum class InkPaper {
    Light,
    Dark,
    Paper,
    Wallpaper,
};

[[nodiscard]] QString nameOfInkPaper(InkPaper paper);
[[nodiscard]] InkPaper inkPaperFromName(const QString& name);

// What the ink is made of.
//
// A drop is ink falling into water: a dark knot at the core with loops
// circling it, a few long rays thrown out on the beat, and soft veils that
// are left on the paper and spread out slowly as they fade. Filaments are
// the older look, thousands of hair-thin strands and nothing left between
// frames.
enum class InkLook {
    Drop,
    Filaments,
};

[[nodiscard]] QString nameOfInkLook(InkLook look);
[[nodiscard]] InkLook inkLookFromName(const QString& name);

// The shape the ink has: what it gathers into when the music stops and
// breathes as, and the shape of the core it is thrown out of while the
// music plays.
enum class InkShape {
    Dot,
    Heart,
};

[[nodiscard]] QString nameOfInkShape(InkShape shape);
[[nodiscard]] InkShape inkShapeFromName(const QString& name);

// How a drop of ink behaves.
struct InkSettings {
    InkQuality quality = InkQuality::Medium;

    // How hard a beat throws ink outwards.
    qreal burst = 0.5;

    // How much the flow curls, and how far the core is allowed to wander
    // off its anchor. Nothing by default: the core is the thing the eye
    // settles on, and a thing the eye settles on that slides about for no
    // reason anybody can hear is a thing the eye keeps having to find
    // again. What the music does to it is squeeze it and stretch it, which
    // happens whether or not it is allowed to drift.
    qreal turbulence = 0.5;
    qreal coreDrift = 0.0;

    // Where the core sits, as a place on the layer with the middle at
    // nought. The drift, if there is any, is around this.
    qreal coreX = 0.0;
    qreal coreY = 0.0;

    // Whether a drop throws a few bundles from where the ink already is
    // rather than only from the core, how many of them, how hard, and how
    // big a drop it takes.
    bool secondary = true;
    qreal secondaryCount = 3.0;
    qreal secondaryStrength = 0.6;
    qreal secondaryFrom = 0.45;

    // The numbers behind the flow, which the editor offers under its own
    // heading. They are here rather than in the view because what a
    // filament does is not a drawing question.
    qreal life = 0.5;
    qreal flowSpeed = 2.6;
    qreal emission = 0.55;
    qreal coherence = 0.8;

    [[nodiscard]] bool isUsable() const;
};

// What the music does to a drop of ink.
//
// Nothing here is a particle and nothing here is a pixel. The filaments are
// moved by the graphics card from where they already were, and what this
// works out is the handful of numbers that movement is given: how hard the
// last beat threw them, how fast the whole flow is running, how much it
// curls, how fine the detail on it is, and where the core they are born
// from has wandered to.
//
// There is no drawing here and no clock of its own: it is moved on by
// whoever is drawing it, by however long has passed.
class InkFlow {
public:
    // How long the slow states take to follow what was heard.
    //
    // Only the slow ones. They already move over seconds, so this is not
    // about smoothing them: it is about the moment a song starts or stops,
    // when they step from nothing to something between two frames.
    static constexpr int kStateFollowsMs = 500;

    // How long a secondary burst lasts, and how long before another one
    // may be lit. A second each way: long enough to read as a burst of
    // its own and short enough that two drops in a bar do not leave the
    // screen full of them.
    static constexpr int kSecondaryMs = 1000;
    static constexpr int kSecondaryApartMs = 1000;

    // How long a drop takes to let go. Far longer than a beat, because a
    // drop is a section arriving rather than a bar: the ink is thrown right
    // across the paper and then has to be seen to curl back out of it.
    static constexpr int kDropFallsMs = 2600;

    // How long a beat takes to disperse once it has landed.
    //
    // There is no rise to match it. A beat has to be on screen in the frame
    // it was heard, so the attack is not followed at all: whatever is heard
    // is taken whole, and only the way back down is smoothed. Anything else
    // is a delay, however small the number on it.
    static constexpr int kDisperseMs = 900;

    // And how the three parts of the sound fall back, which is gentler:
    // these set how the flow runs rather than throwing anything. They have
    // no rise either, for the same reason.
    static constexpr int kFallMs = 700;

    // How hard a beat squeezes the core, and how quickly that goes. The
    // core is the thing the eye is on, so its answer is the quickest part
    // of the whole effect.
    static constexpr int kPulseMs = 260;

    // How quickly a hi-hat's brightening is gone again.
    static constexpr int kHatMs = 120;

    // How fast the flow runs with a song playing quietly. Never nothing:
    // ink that stopped moving would be a picture of ink.
    //
    // And not nearly nothing either. A strand is as long as the distance a
    // filament covered in the time its record holds, so a flow slowed to a
    // tenth does not draw slow long strands, it draws short stubs. A held
    // passage is meant to be long and wavy, and that is a third of the
    // speed with a much coarser field rather than a twentieth of it.
    static constexpr qreal kSlowestFlow = 0.34;

    // How fast the core wanders round the paper when it is allowed to, in
    // turns a second, and how far from its anchor it goes at full drift.
    static constexpr qreal kCoreTurnsPerSecond = 0.021;
    static constexpr qreal kCoreReach = 0.09;

    // How far the core is squeezed and stretched by the music, as a share
    // of its own size. Small on purpose: this is the thing that reads as
    // the core answering, and a core that visibly changes size is a core
    // that is being animated at you.
    static constexpr qreal kCoreSqueeze = 0.35;

    // How long the ink takes to gather itself back into the core once the
    // music stops. After that it is a small dot that goes on breathing for
    // as long as it is on screen.
    //
    // Filaments frozen in mid-air is what a scene that simply stopped
    // would look like, and it reads as a crash rather than as a pause. So
    // there is somewhere for them to go first.
    static constexpr int kGatherMs = 2600;

    // How fast the gathered cluster breathes, in turns a second.
    // Slow, about eight seconds a breath: a resting thing, not a pulse.
    static constexpr qreal kClusterTurnsPerSecond = 0.125;

    // And how much faster it comes apart than it gathered. A song starting
    // should look like the cluster bursting, not like it slowly changing
    // its mind, so from fully gathered it is loose again inside a second.
    static constexpr qreal kBurstsApartTimes = 6.0;

    InkFlow() = default;

    void configure(const InkSettings& settings);
    [[nodiscard]] InkSettings settings() const;

    void reset();

    // Moves it on. An inactive source is a stopped song: the flow settles
    // and the ink is left where it lies.
    void advance(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // How hard the last beat threw the ink, from nothing to full. What a
    // strand's speed is at the moment it is born.
    [[nodiscard]] qreal burst() const;

    // How much the core is lit and swollen by the beat just heard. It is
    // the fastest thing here, up in one frame and back down over a
    // quarter of a second.
    [[nodiscard]] qreal pulse() const;

    // How brightly the strands are drawn, which the top of the sound
    // lifts. How much fine jitter it puts on them is detail(), below.
    [[nodiscard]] qreal brightness() const;

    // How much the core is drawn in and how far it is pulled out of round,
    // both from the music and both small. One is the swell closing it up;
    // the other is the beat and the drop opening it out.
    [[nodiscard]] qreal coreSqueeze() const;
    [[nodiscard]] qreal coreStretch() const;

    // What the music has been doing over seconds rather than this instant,
    // as it was handed over. The drop is this engine's own envelope of it
    // rather than the moment: it lands whole on the frame it is heard and
    // lets go over a couple of seconds.
    [[nodiscard]] qreal intensity() const;
    [[nodiscard]] qreal character() const;
    [[nodiscard]] qreal buildUp() const;
    [[nodiscard]] qreal drop() const;
    [[nodiscard]] bool isSilent() const;

    // How strongly the secondary emitters are burning, from nothing to
    // full, and which burst this is. The second is a number that changes
    // every time one is lit, so that whoever draws them picks different
    // filaments to light each time.
    [[nodiscard]] qreal secondary() const;
    [[nodiscard]] qreal secondaryEpoch() const;

    // How far the ink has been gathered back into the core, from loose at
    // nothing to a tight cluster at one. It rises while nothing is playing
    // and falls the moment something is, so a song starting bursts the
    // cluster apart again.
    [[nodiscard]] qreal settle() const;

    // How far round the gathered cluster's slow breath has gone.
    [[nodiscard]] qreal clusterBreath() const;

    // How fast the whole flow runs, which the bottom of the sound sets.
    // Never nothing while a song is on.
    [[nodiscard]] qreal flow() const;

    // How much the flow curls, from the middle of the sound, and how fine
    // the detail on it is, from the top.
    [[nodiscard]] qreal turbulence() const;
    [[nodiscard]] qreal detail() const;

    // The three parts of the sound as they were heard, before any of the
    // settings got at them. Nothing in the drawing uses these: they are
    // for the beat meter, which exists to answer "why does that feel
    // late", and an answer in terms of a number that has already been
    // scaled by two settings is not an answer.
    [[nodiscard]] qreal low() const;
    [[nodiscard]] qreal middle() const;
    [[nodiscard]] qreal high() const;

    // Where the core the strands are born from has wandered to, as a place
    // on the paper with the middle at nought.
    [[nodiscard]] QPointF core() const;

    // How far the flow has travelled, which is what the noise is sampled
    // at. It only ever goes forwards, so the ink never rewinds.
    [[nodiscard]] qreal travelled() const;

    // Never. Unlike everything else in a scene, ink with nothing playing is
    // not still: it is a dot breathing at the core, and a dot that stopped
    // breathing would be the freeze this exists to avoid. Whoever draws it
    // keeps drawing for as long as it can be seen; the view already stops
    // the moment the desktop is covered or the lyrics are hidden.
    [[nodiscard]] bool isAtRest() const;

private:
    InkSettings m_settings;

    qreal m_burst = 0.0;
    qreal m_pulse = 0.0;
    qreal m_drop = 0.0;

    // What the music has been doing over seconds, smoothed on the way in so
    // that a scene does not step between two states. The drop is not among
    // them: a drop smoothed is a drop that arrives late.
    // How much of the secondary burst is left, which one it is, and how
    // long until another may be lit.
    qreal m_secondary = 0.0;
    qreal m_secondaryEpoch = 0.0;
    qreal m_secondaryApartMs = 0.0;

    qreal m_intensity = 0.0;
    qreal m_character = 0.0;
    qreal m_buildUp = 0.0;
    bool m_silent = true;
    qreal m_low = 0.0;
    qreal m_middle = 0.0;
    qreal m_high = 0.0;

    // The drums, told apart: the kick beats the core, the snare throws the
    // rays, the hi-hat brightens the strands for a moment.
    DrumHits m_drums;
    qreal m_hat = 0.0;

    qreal m_travelled = 0.0;
    qreal m_coreAngle = 0.0;

    // How far through gathering the ink is, in milliseconds, and how far
    // round the cluster's breath has gone.
    qreal m_settledMs = 0.0;
    qreal m_clusterAngle = 0.0;
};

}  // namespace lw::style
