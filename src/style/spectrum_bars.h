#pragma once

#include "core/i_rhythm_source.h"

#include <QList>
#include <QtGlobal>

namespace lw::style {

// How a row of bars answers the music.
//
// The numbers a user can reach are here; everything else about how a bar
// moves is how a meter behaves and is not anybody's setting.
struct SpectrumSettings {
    // How many bars. Sixteen reads as a handful of bands, a hundred and
    // twenty-eight as a wall of sound.
    int count = 48;

    // How quickly a bar reaches a louder sound, and how slowly it falls
    // back. Rising fast and falling slowly is what makes a meter readable:
    // the eye is given time to see what it missed.
    int riseMs = 60;
    int fallMs = 320;

    // How much each bar is pulled towards its neighbours, from none to
    // all of it. Without this, a band with nothing in it stands perfectly
    // still while the ones beside it move, which reads as broken.
    qreal smoothness = 0.5;

    // Whether a mark is left at the top of each bar, resting there before
    // it falls.
    bool peaks = false;

    // Bass in the middle and the treble out to both sides, instead of low
    // to high across the screen.
    bool mirrored = false;

    [[nodiscard]] bool isUsable() const;
};

// A row of bars that follows the spectrum.
//
// The analyser hands over however many bands it was asked for, and they are
// not what a row of bars wants: the top of the spectrum is always quieter
// than the bottom, so bars drawn straight from it are a slope that barely
// moves at one end. Each bar therefore measures itself against its own
// recent loudest, which it forgets slowly. A quiet song fills the screen as
// much as a loud one, and the treble end moves as much as the bass end.
//
// There is no drawing here and no clock of its own: it is moved on by
// whoever is drawing it, by however long has passed.
class SpectrumBars {
public:
    // As many as a row can hold before one bar is thinner than a line.
    static constexpr int kMostBars = 256;
    static constexpr int kFewestBars = 8;

    // How much a bar breathes with the row while it has nothing of its
    // own: enough to see, far too little to read as a level.
    static constexpr qreal kIdleShare = 0.07;

    // How fast that breathing goes round, in turns a second.
    static constexpr qreal kIdlePerSecond = 0.22;

    // How long a bar's own loudest takes to be forgotten. Long enough to
    // remember the chorus through the verse, so that a quiet passage stands
    // lower than a loud one instead of being raised to meet it; short
    // enough that a quiet song still fills the row after a while.
    static constexpr int kForgetsMs = 14000;

    // How long a peak rests at the top before it starts to fall, and how
    // fast it is falling, in rows a second, a second after it started:
    // it falls as a thing dropped does, slowly and then quickly.
    static constexpr int kPeakRestsMs = 320;
    static constexpr qreal kPeakGravity = 3.2;

    // How much of a bar's height carries to the bar beside it at the most
    // smoothness; none at all with none. Every bar then stands at least
    // that share of the tallest near it, and the row reads as hills rather
    // than as teeth.
    static constexpr qreal kMostCarried = 0.82;

    // How much the whole row stands up on a kick, as a share of a bar, and
    // how quickly it settles again.
    static constexpr qreal kKickLift = 0.16;
    static constexpr int kKickSettlesMs = 240;

    SpectrumBars() = default;

    void configure(const SpectrumSettings& settings);
    [[nodiscard]] SpectrumSettings settings() const;

    // Everything back to nothing.
    void reset();

    // Moves the bars on. An inactive source is silence: everything falls
    // back to nothing and stays there.
    void advance(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // How tall that bar is, from nothing to full.
    [[nodiscard]] qreal heightOf(int bar) const;

    // Where that bar's mark is, which is at or above the bar itself.
    [[nodiscard]] qreal peakOf(int bar) const;

    // The drums, for a look that answers them with more than its height:
    // the kick as it dies away, how long ago it struck, the hi-hat, and a
    // clock that runs with the row, all in seconds or from nothing to one.
    [[nodiscard]] qreal kicked() const;
    [[nodiscard]] qreal sinceKickSeconds() const;
    [[nodiscard]] qreal hat() const;
    [[nodiscard]] qreal seconds() const;

    // True while every bar is down and nothing is left falling, which is
    // when whoever is drawing them can stop.
    [[nodiscard]] bool isAtRest() const;

private:
    struct Bar {
        // What the band is doing, as a share of this bar's own loudest.
        qreal level = 0.0;

        // The loudest this bar has been lately, which is what it measures
        // itself against.
        qreal loudest = 0.0;

        // How tall it is drawn: its level, carried up by the bars beside
        // it and by the kick.
        qreal shown = 0.0;

        qreal peak = 0.0;
        qreal peakRestedMs = 0.0;
        qreal peakSpeed = 0.0;
    };

    // Which part of the spectrum that bar listens to.
    [[nodiscard]] qreal bandOf(const core::RhythmFrame& frame, int bar) const;

    // Pulls every bar towards the ones beside it, so a quiet band moves
    // gently with its surroundings instead of standing still.
    void couple();

    // Every bar at least a share of the tallest near it, falling away with
    // distance, and the whole row lifted by the kick.
    void shape();

    // The kick as a light would take it, and when it last struck.
    void hearDrums(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // Each bar's mark carried up by it, resting, and then dropping.
    void movePeaks(int elapsedMs);

    // How far round the breathing has gone, for the bars with nothing of
    // their own to do.
    qreal m_idlePhase = 0.0;

    // The loudest anything in the row has been lately, which is what says
    // whether a band is quiet or the whole song is.
    qreal m_loudestOfAll = 0.0;

    // The kick as the row feels it: at once, and settling.
    qreal m_kick = 0.0;

    // The same for a light, which lingers longer than the row's height
    // does; what the drum was doing the last time it was looked at, which
    // is how a new one is told from the last one ringing on; how long ago
    // it struck, a long time being never; the hi-hat; and the clock.
    static constexpr qreal kLongAgo = 10.0;
    qreal m_kicked = 0.0;
    qreal m_drumBefore = 0.0;
    qreal m_sinceKick = kLongAgo;
    qreal m_hat = 0.0;
    qreal m_seconds = 0.0;

    SpectrumSettings m_settings;
    QList<Bar> m_bars;
};

}  // namespace lw::style
