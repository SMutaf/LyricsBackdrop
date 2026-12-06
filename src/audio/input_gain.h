#pragma once

#include <QtGlobal>

namespace lw::audio {

// What the gain is allowed to do.
struct InputGainSettings {
    // Whether to do anything at all.
    bool enabled = true;

    // How loud the loudest of it should come out, as a root-mean-square
    // of samples between minus one and one. A long way below full scale,
    // because this is a level to aim at and not a limiter: music already
    // louder than this is turned down, not clipped.
    double target = 0.10;

    // The most it may ever multiply by, and the most it may divide by. A
    // cap matters more than it looks: without one, the silence between two
    // songs is amplified until the noise floor of somebody's sound card is
    // a drum kit.
    double mostGain = 24.0;

    // And below this, a block is silence rather than something quiet.
    double silenceLevel = 0.0012;

    // How long it takes to notice the song has got louder, and how long
    // to accept that it has got quieter.
    //
    // These are not the same number, and that is the whole of how the
    // song's own dynamics survive. What the gain works to is not how loud
    // the music is now but how loud it has lately been at its loudest, so
    // a quiet verse is quiet because it is quieter than the chorus was
    // rather than being wound up to meet it. Aim at the current level
    // instead and every section comes out the same, which is a drawing
    // that does not know a chorus from an intro.
    // Both slow. Rising quickly sounds right and is not: a drop is a
    // level that jumps five-fold, and a gain that has taken it back out
    // within a couple of seconds has taken it out before anything
    // downstream could notice there had been one. Only a step -- a level
    // that moved while the sound did not -- is allowed to be quick.
    int risesOverMs = 15000;
    int settlesOverMs = 60000;

    // And how fast it moves once it is sure it is looking at a volume
    // knob rather than at the music.
    int afterAStepMs = 1200;

    // What counts as a step rather than the music: this much louder or
    // quieter than it had been, held for this long, with the sound itself
    // unchanged.
    double stepFactor = 1.5;
    int stepHoldsForMs = 400;

    // And how far the sound is allowed to have changed while that
    // happened, as a share of what it was. Turning a volume knob scales
    // every sample and changes nothing about what is playing; a chorus
    // arriving brings in drums and cymbals and changes it a great deal.
    double stepKeepsShapeWithin = 0.18;

    [[nodiscard]] bool isUsable() const;
};

// Undoing the volume knob.
//
// What is captured is what comes out of the speakers, which means it is
// whatever the player's volume slider left of it. Turn Spotify down by half
// and every level, every beat and every drop halves with it, and the
// drawing goes quiet for a reason that has nothing to do with the music.
//
// So the level is tracked and taken out -- but slowly, because a gain that
// follows the sound closely undoes the volume knob and the quiet verse
// before the loud chorus along with it, and the second of those is the
// thing most worth drawing. The reference here moves over a minute, far
// slower than any phrase.
//
// Which leaves the question of how a volume change is ever noticed at all,
// since it looks exactly like a chorus arriving: a level that goes up and
// stays up. The answer is that it does not look like one. Turning a knob
// multiplies every sample by the same number and changes nothing about
// what is playing; a chorus brings in drums and cymbals. So the shape of
// the sound is measured as well, in a way that is unchanged by scaling,
// and the gain is only allowed to hurry when the level moved and the shape
// did not.
//
// It is a plain class driven by whoever has the samples: a block in, a
// multiplier out.
class InputGain {
public:
    InputGain() = default;

    void configure(const InputGainSettings& settings);
    [[nodiscard]] InputGainSettings settings() const;

    void reset();

    // One block of samples, and how long it is worth. Returns what to
    // multiply it by.
    [[nodiscard]] double gainFor(const float* samples, int count, double forMs);

    // What it settled on last, the level it heard before any of it, and
    // whether it is currently hurrying after a volume change.
    [[nodiscard]] double gain() const;
    [[nodiscard]] double heardLevel() const;
    [[nodiscard]] bool isFollowingAStep() const;

private:
    InputGainSettings m_settings;

    // The level it is working to, and the quicker reading it is compared
    // against to notice a change.
    double m_reference = 0.0;
    double m_quick = 0.0;
    bool m_heardAnything = false;

    // How bright the sound is, in a measure that scaling every sample
    // leaves exactly alone: the energy of the difference between one
    // sample and the next against the energy of the samples. A sine at
    // half the volume has the same number; a sine an octave up does not.
    double m_shape = 0.0;
    double m_shapeWas = 0.0;

    // How long the level has disagreed with the reference while the shape
    // has not. A disagreement that holds, without the sound changing, is
    // somebody's volume knob.
    double m_disagreedForMs = 0.0;
    bool m_hurrying = false;

    double m_gain = 1.0;
};

}  // namespace lw::audio
