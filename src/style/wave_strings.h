#pragma once

#include "core/i_rhythm_source.h"

#include <QList>
#include <QString>
#include <QtGlobal>

namespace lw::style {

// Which part of the sound a set of strings listens to.
//
// The ranges are here, in one place, because what counts as a guitar is a
// matter of taste and because the thing that reads them should not have to
// know how a spectrum is divided up.
enum class WaveSource {
    Guitar,
    Bass,
    Treble,
    Beat,

    // One drum each, where the source tells them apart; nothing where not.
    Kick,
    Snare,
    HiHat,
};

struct SourceRange {
    WaveSource source = WaveSource::Guitar;

    // What it covers. A beat is not a range and leaves these at nothing.
    qreal lowHz = 0.0;
    qreal highHz = 0.0;
};

// Every source there is, with what it listens to.
[[nodiscard]] const QList<SourceRange>& sourceRanges();

// The id a document holds, and back again. An id nobody knows reads as the
// one a scene gets when nobody chose.
[[nodiscard]] QString nameOfWaveSource(WaveSource source);
[[nodiscard]] WaveSource waveSourceFromName(const QString& name);

// How much of that part of the sound is there, from nothing to full.
[[nodiscard]] qreal levelOf(const core::RhythmFrame& frame, WaveSource source);

// How a set of strings is laid out against the same wave.
enum class StringMode {
    // All of them the same, like ribbons side by side.
    Ribbon,

    // The same wave, smaller the further down it is.
    Fan,

    // The same wave, arriving a little later the further down it is, so
    // that the movement travels down the set.
    Echo,

    // Not the two travelling waves but one steady wave whose height is the
    // spectrum, bass in the middle and the treble out towards the ends. A
    // hit is born in the middle and spreads outwards, and between hits the
    // line lies flat: a sound wave drawn on a screen.
    Bell,
};

[[nodiscard]] QString nameOfStringMode(StringMode mode);
[[nodiscard]] StringMode stringModeFromName(const QString& name);

// How a set of strings behaves.
struct StringSettings {
    // Three is a tidy group and six is as many as reads as a group rather
    // than a texture.
    int count = 3;

    // How many waves fit across the width. Few is a slow swell; many is a
    // sound wave on a screen.
    qreal waves = 10.0;

    // How far the middle of a string travels at full level, as a fraction
    // of the screen's height.
    qreal amplitude = 0.08;

    // And as far as it may ever go, whatever the music does. What keeps a
    // loud song off the words.
    qreal maxHeight = 0.14;

    StringMode mode = StringMode::Ribbon;
    WaveSource source = WaveSource::Guitar;

    // Bell only. How slowly a band lets go of a sound it has reached.
    int releaseMs = 300;

    // How much later the ends hear the sound than the middle, which is
    // what makes a hit open outwards rather than appear whole.
    int spreadMs = 90;

    // How strictly the outline is held to one smooth hump, falling from
    // the middle outwards. At nothing every band moves its own part of the
    // line, which reads as noise; at one the line keeps its pattern.
    qreal smoothness = 1.0;

    // How fast the wave under the outline drifts, in cycles a second.
    qreal flow = 0.7;

    [[nodiscard]] bool isUsable() const;
};

// The shape every string has, at that point along it, from the left end at
// nought to the right end at one.
//
// Two waves of nearly the same length added together, which is what gives a
// sound wave its beating — long swells with a quiet place between them — and
// a window that holds both ends still and lets the middle move. The two run
// in opposite directions, so the pattern never settles into a picture.
//
// It is here rather than in whatever draws it so that the curve measured by
// a test and the curve on the screen are the same curve.
[[nodiscard]] qreal waveAt(qreal along, qreal waves, qreal phaseOne, qreal phaseTwo);

// The bell's shape at that point along the line: one steady wave, centred,
// under an outline given from the middle (first) to the end (last). The
// outline is the same on both sides, so the line is too.
//
// Here for the same reason as the curve above: the drawing and the tests
// read the same function.
[[nodiscard]] qreal bellAt(qreal along, qreal waves, qreal phase, const QList<qreal>& outline);

// A set of strings that all move as one.
//
// They are one wave, drawn several times: the same shape, the same phase,
// and either the same size or a smaller one the further down the set it is.
// Strings that moved independently would be a tangle; these read as one
// thing with a thickness.
//
// What moves them is the level of whatever they listen to, with a fast
// attack and a slow release, so they swell with the music and settle rather
// than flicking. At silence they are straight.
//
// There is no drawing here and no clock of its own: it is moved on by
// whoever is drawing it, by however long has passed.
class WaveStrings {
public:
    // How much longer the second wave is than the first. Close enough to
    // beat against it slowly, far enough that the beat is visible.
    static constexpr qreal kSecondWaveRatio = 1.12;

    // How sharply the window holds the ends. Above one, the middle is wide
    // and the ends come in quickly.
    static constexpr qreal kWindowPower = 1.6;

    // How fast the two waves travel, in cycles a second, one each way.
    static constexpr qreal kTravelPerSecond = 0.11;

    // How quickly the strings reach a louder sound and how slowly they let
    // go of it.
    static constexpr int kAttackMs = 90;
    static constexpr int kReleaseMs = 460;

    // How far behind the string above it each string runs in echo.
    static constexpr int kEchoPerStringMs = 100;

    // How much fainter each string is than the one above it.
    static constexpr qreal kFadePerString = 0.86;

    // The bell's outline, as this many points from the middle to an end.
    static constexpr int kBellPoints = 96;

    // How quickly a band of the bell reaches a louder sound. Short, so a
    // hit lands with the hit.
    static constexpr int kBellAttackMs = 12;

    // And how much smaller, in fan.
    static constexpr qreal kFanPerString = 0.7;

    WaveStrings() = default;

    void configure(const StringSettings& settings);
    [[nodiscard]] StringSettings settings() const;

    // Everything back to straight.
    void reset();

    // Moves the wave on. An inactive source is silence: the strings settle
    // and stay straight.
    void advance(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // How far the string is from straight at that point along it. A
    // fraction of the screen's height, and zero at both ends whatever is
    // happening.
    [[nodiscard]] qreal displacementAt(int string, qreal along) const;

    // How far that string is swinging, as a fraction of the screen's
    // height: the amplitude the wave is drawn at.
    [[nodiscard]] qreal amplitudeOf(int string) const;

    // How faint it is, which is what sets one string behind another.
    [[nodiscard]] qreal fadeOf(int string) const;

    // How much is moving in that string, from nothing to full. What a glow
    // follows.
    [[nodiscard]] qreal energyOf(int string) const;

    // Where the two waves have travelled to. They are shared: every string
    // is the same wave.
    [[nodiscard]] qreal phaseOne() const;
    [[nodiscard]] qreal phaseTwo() const;

    // True while every string is straight and nothing is feeding them.
    [[nodiscard]] bool isAtRest() const;

    // The bell's outline, from the middle to an end, from nothing to one
    // and already nothing at the end. Empty in the other modes.
    [[nodiscard]] const QList<qreal>& outline() const;

    // Where the bell's wave has drifted to.
    [[nodiscard]] qreal carrierPhase() const;

private:
    void advanceBell(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // A band as it was that long ago, between two of the moments kept.
    [[nodiscard]] qreal bandAgo(qreal ms, qreal band) const;

    // The level as that string hears it, which in echo is the level as it
    // was a moment ago.
    [[nodiscard]] qreal levelFor(int string) const;

    void remember(qreal level, int elapsedMs);

    StringSettings m_settings;

    // What the source is doing, already followed.
    qreal m_level = 0.0;

    // The last second or so of it, for the strings that run late.
    QList<qreal> m_history;
    qreal m_carriedMs = 0.0;

    qreal m_phaseOne = 0.0;
    qreal m_phaseTwo = 0.0;

    // The bell: every band of the spectrum, followed; the last moments of
    // them, newest first, for the ends that hear late; the loudest any band
    // has been lately, which the outline is measured against; the outline
    // itself; and the wave under it.
    QList<qreal> m_bands;
    QList<QList<qreal>> m_bandHistory;
    qreal m_bandCarriedMs = 0.0;
    qreal m_loudest = 0.0;
    QList<qreal> m_outline;
    qreal m_carrier = 0.0;
};

}  // namespace lw::style
