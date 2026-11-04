#pragma once

#include "core/i_rhythm_source.h"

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

// Black ink on white paper, or the other way round.
enum class InkPaper {
    Light,
    Dark,
};

[[nodiscard]] QString nameOfInkPaper(InkPaper paper);
[[nodiscard]] InkPaper inkPaperFromName(const QString& name);

// How a drop of ink behaves.
struct InkSettings {
    InkQuality quality = InkQuality::Medium;

    // How hard a beat throws ink outwards.
    qreal burst = 0.5;

    // How much the flow curls, and how fast the core wanders.
    qreal turbulence = 0.5;
    qreal coreDrift = 0.5;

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
    // How quickly a beat arrives and how slowly the ink stops carrying it.
    // A burst is a throw, so it lands at once and takes a long time to
    // disperse.
    static constexpr int kThrowMs = 70;
    static constexpr int kDisperseMs = 1400;

    // And how the three parts of the sound are followed, which is gentler:
    // these set how the flow runs rather than throwing anything.
    static constexpr int kRiseMs = 180;
    static constexpr int kFallMs = 900;

    // How fast the flow runs with a song playing quietly. Never nothing:
    // ink that stopped moving would be a picture of ink.
    static constexpr qreal kSlowestFlow = 0.22;

    // How fast the core wanders round the paper, in turns a second, and how
    // far from the middle it goes.
    static constexpr qreal kCoreTurnsPerSecond = 0.021;
    static constexpr qreal kCoreReach = 0.09;

    // How long the ink takes to gather itself back into the core once the
    // music stops, and how long it then goes on breathing there before
    // there is nothing left worth drawing.
    //
    // Filaments frozen in mid-air is what a scene that simply stopped
    // would look like, and it reads as a crash rather than as a pause. So
    // there is somewhere for them to go first.
    static constexpr int kGatherMs = 2600;
    static constexpr int kBreatheMs = 1700;

    // How fast the gathered cluster breathes, in turns a second.
    static constexpr qreal kClusterTurnsPerSecond = 0.33;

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

    // Where the core the strands are born from has wandered to, as a place
    // on the paper with the middle at nought.
    [[nodiscard]] QPointF core() const;

    // How far the flow has travelled, which is what the noise is sampled
    // at. It only ever goes forwards, so the ink never rewinds.
    [[nodiscard]] qreal travelled() const;

    // True while nothing is feeding it and nothing it was fed is still
    // letting go, which is when whoever is drawing it can stop.
    [[nodiscard]] bool isAtRest() const;

private:
    InkSettings m_settings;

    qreal m_burst = 0.0;
    qreal m_low = 0.0;
    qreal m_middle = 0.0;
    qreal m_high = 0.0;

    qreal m_travelled = 0.0;
    qreal m_coreAngle = 0.0;

    // How far through gathering the ink is, in milliseconds, and how far
    // round the cluster's breath has gone.
    qreal m_settledMs = 0.0;
    qreal m_clusterAngle = 0.0;

    bool m_fed = false;
};

}  // namespace lw::style
