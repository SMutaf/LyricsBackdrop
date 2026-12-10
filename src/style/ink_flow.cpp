#include "style/ink_flow.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::style {
namespace {

constexpr qreal kQuiet = 0.004;

[[nodiscard]] qreal towards(qreal held, qreal wanted, int overMs, int elapsedMs) {
    if (overMs <= 0) {
        return wanted;
    }

    const qreal step = 1.0 - std::exp(-static_cast<double>(elapsedMs) / (overMs / 3.0));
    return held + (wanted - held) * step;
}

// Up at once, down slowly.
//
// A beat that is smoothed on the way up is a beat that arrives late, and
// late is the one thing the eye notices: the ink has to move on the frame
// the drum was heard. So whatever is heard is taken whole, and only the
// way back down is a curve.
[[nodiscard]] qreal followed(qreal held, qreal heard, int downMs, int elapsedMs) {
    if (heard >= held) {
        return heard;
    }

    const qreal moved = towards(held, heard, downMs, elapsedMs);
    return moved < kQuiet ? 0.0 : moved;
}

}  // namespace

QString nameOfInkQuality(InkQuality quality) {
    switch (quality) {
    case InkQuality::Low:
        return QStringLiteral("low");
    case InkQuality::High:
        return QStringLiteral("high");
    case InkQuality::Medium:
        break;
    }

    return QStringLiteral("medium");
}

InkQuality inkQualityFromName(const QString& name) {
    if (name == QStringLiteral("low")) {
        return InkQuality::Low;
    }
    if (name == QStringLiteral("high")) {
        return InkQuality::High;
    }

    return InkQuality::Medium;
}

int particlesIn(InkQuality quality) {
    // Hundreds, not tens of thousands.
    //
    // Thirty thousand filaments each leaving a trail is not a drawing of
    // ink, it is a drawing of fog: every part of the paper has something
    // faint on it and nothing stands out. Ink in water is mostly clean
    // water with a few dozen clear ribbons in it, so there are a few dozen
    // bundles here and eight filaments to a bundle.
    //
    // Each is a square number, because the state they live in is a square
    // of texels.
    switch (quality) {
    case InkQuality::Low:
        return 256;
    case InkQuality::High:
        return 4096;
    case InkQuality::Medium:
        break;
    }

    return 1024;
}

QString nameOfInkPaper(InkPaper paper) {
    switch (paper) {
    case InkPaper::Dark:
        return QStringLiteral("dark");
    case InkPaper::Paper:
        return QStringLiteral("paper");
    case InkPaper::Wallpaper:
        return QStringLiteral("auto");
    case InkPaper::Light:
        break;
    }

    return QStringLiteral("light");
}

InkPaper inkPaperFromName(const QString& name) {
    if (name == QStringLiteral("dark")) {
        return InkPaper::Dark;
    }
    if (name == QStringLiteral("paper")) {
        return InkPaper::Paper;
    }
    if (name == QStringLiteral("auto")) {
        return InkPaper::Wallpaper;
    }

    return InkPaper::Light;
}

QString nameOfInkLook(InkLook look) {
    switch (look) {
    case InkLook::Filaments:
        return QStringLiteral("filaments");
    case InkLook::Drop:
        break;
    }

    return QStringLiteral("drop");
}

InkLook inkLookFromName(const QString& name) {
    return name == QStringLiteral("filaments") ? InkLook::Filaments : InkLook::Drop;
}

QString nameOfInkShape(InkShape shape) {
    switch (shape) {
    case InkShape::Heart:
        return QStringLiteral("heart");
    case InkShape::Dot:
        break;
    }

    return QStringLiteral("dot");
}

InkShape inkShapeFromName(const QString& name) {
    return name == QStringLiteral("heart") ? InkShape::Heart : InkShape::Dot;
}

bool InkSettings::isUsable() const {
    return burst >= 0.0 && turbulence >= 0.0 && coreDrift >= 0.0 && life > 0.0 && flowSpeed > 0.0 &&
           emission > 0.0 && coherence >= 0.0;
}

void InkFlow::configure(const InkSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    m_settings = settings;
}

InkSettings InkFlow::settings() const {
    return m_settings;
}

void InkFlow::reset() {
    m_burst = 0.0;
    m_pulse = 0.0;
    m_drop = 0.0;
    m_secondary = 0.0;
    m_secondaryApartMs = 0.0;
    m_intensity = 0.0;
    m_character = 0.0;
    m_buildUp = 0.0;
    m_silent = true;
    m_low = 0.0;
    m_middle = 0.0;
    m_high = 0.0;

    m_settledMs = 0.0;
    m_drums = DrumHits();
    m_hat = 0.0;
}

void InkFlow::advance(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    const qreal seconds = elapsedMs / 1000.0;

    const qreal heardLow = active ? std::clamp<qreal>(frame.bass, 0.0, 1.0) : 0.0;
    const qreal heardMiddle = active ? std::clamp<qreal>(frame.mid, 0.0, 1.0) : 0.0;
    const qreal heardHigh = active ? std::clamp<qreal>(frame.treble, 0.0, 1.0) : 0.0;

    m_low = followed(m_low, heardLow, kFallMs, elapsedMs);
    m_middle = followed(m_middle, heardMiddle, kFallMs, elapsedMs);
    m_high = followed(m_high, heardHigh, kFallMs, elapsedMs);

    // A throw rather than a swell: it lands on the beat and disperses over
    // the bars after it, which is what makes a tendril shoot out and then
    // take its time curling away.
    const qreal beat = active ? std::clamp<qreal>(frame.beatStrength, 0.0, 1.0) : 0.0;
    const qreal thrown = std::max(beat, heardLow * 0.45);

    // Where the drums are told apart they share the work: the snare is what
    // throws, the kick is what the core beats to. Each keeps a little of
    // the other, so that a song with only one of them still moves both.
    m_drums.hear(frame, active, seconds);
    const qreal throwsWith =
        m_drums.apart ? std::max({m_drums.snare, m_drums.kick * 0.6, heardLow * 0.45}) : thrown;
    const qreal beatsWith =
        m_drums.apart ? std::max({m_drums.kick, m_drums.snare * 0.4, beat * 0.5, heardLow * 0.45})
                      : thrown;

    m_burst = followed(m_burst, throwsWith, kDisperseMs, elapsedMs);

    // The core answers its beat harder and for less long.
    m_pulse = followed(m_pulse, beatsWith, kPulseMs, elapsedMs);

    m_hat = followed(m_hat, m_drums.hat, kHatMs, elapsedMs);

    // --- and what the music has been doing over the last several seconds ---

    // Smoothed on the way in, so that moving from one of these to another
    // is something the ink does over a second rather than between two
    // frames. They already move slowly; this is about the moment a song
    // starts or stops, when they jump.
    const core::MusicState heard = active ? frame.music : core::MusicState{};

    m_intensity = towards(
        m_intensity, std::clamp<qreal>(heard.intensity, 0.0, 1.0), kStateFollowsMs, elapsedMs);
    m_character = towards(
        m_character, std::clamp<qreal>(heard.character, 0.0, 1.0), kStateFollowsMs, elapsedMs);
    m_buildUp =
        towards(m_buildUp, std::clamp<qreal>(heard.buildUp, 0.0, 1.0), kStateFollowsMs, elapsedMs);
    m_silent = !active || heard.silent;

    // Except the drop, which is the one thing here that is not allowed to
    // be late. It lands whole on the frame it is heard and then lets go
    // over a couple of seconds, which is the ink being thrown across the
    // paper and curling back out of it.
    m_drop = followed(m_drop, std::clamp<qreal>(heard.drop, 0.0, 1.0), kDropFallsMs, elapsedMs);

    // And a drop big enough lights a few of the filaments already out on
    // the paper, which throw bundles of their own from where they are.
    //
    // Which filaments is not a question this can answer: it does not know
    // where any of them are, and the one thing that does is the card. So
    // what it decides is when and how hard, and it changes a number every
    // time so that whoever draws them lights different ones each time.
    m_secondaryApartMs = std::max<qreal>(0.0, m_secondaryApartMs - elapsedMs);

    const qreal struckHard = std::clamp<qreal>(heard.drop, 0.0, 1.0);

    if (m_settings.secondary && struckHard >= m_settings.secondaryFrom &&
        m_secondaryApartMs <= 0.0) {
        m_secondary = 1.0;
        m_secondaryApartMs = kSecondaryApartMs;
        m_secondaryEpoch = std::fmod(m_secondaryEpoch + 1.0, 4096.0);
    } else {
        // All the way to nothing, not nearly to nothing. A burst that
        // never quite finishes is one the next drop has to wait behind.
        const qreal left = towards(m_secondary, 0.0, kSecondaryMs, elapsedMs);
        m_secondary = left < kQuiet ? 0.0 : left;
    }

    // How far the flow has carried, which only ever goes forwards.
    m_travelled += flow() * seconds;

    // And where the core has wandered to, which is slow and its own.
    m_coreAngle = std::fmod(
        m_coreAngle + kCoreTurnsPerSecond * (0.4 + 1.2 * m_settings.coreDrift) * seconds, 1.0);

    const bool hearing = active && (heardLow > kQuiet || heardMiddle > kQuiet ||
                                    heardHigh > kQuiet || beat > kQuiet);

    // With nothing playing the ink is gathered back into the core rather
    // than left hanging where it was. Filaments frozen in mid-air read as
    // a crash; ink drawing itself together reads as a pause.
    //
    // The moment something plays again it comes apart, and quickly: a song
    // starting should look like the cluster bursting, not like it slowly
    // changing its mind.
    if (hearing) {
        m_settledMs = std::max<qreal>(0.0, m_settledMs - elapsedMs * kBurstsApartTimes);
    } else {
        m_settledMs = std::min<qreal>(kGatherMs, m_settledMs + elapsedMs);
    }

    // The gathered cluster breathes while it is there, which is what keeps
    // a paused song from looking like a stopped one.
    m_clusterAngle = std::fmod(m_clusterAngle + kClusterTurnsPerSecond * seconds, 1.0);
}

qreal InkFlow::burst() const {
    // A drop is a burst that dwarfs any beat, which is the whole point of
    // telling them apart: on a drop the ink is thrown right across the
    // paper and only then starts curling.
    return std::clamp(m_burst + 2.2 * m_drop, 0.0, 3.0) * m_settings.burst;
}

qreal InkFlow::pulse() const {
    return m_pulse;
}

qreal InkFlow::brightness() const {
    // Lit by the top of the sound as well, so a bright passage is a bright
    // drawing rather than a bigger one.
    return 0.65 + 0.35 * std::clamp(std::max(m_high, m_hat), 0.0, 1.0);
}

qreal InkFlow::settle() const {
    return std::clamp(m_settledMs / kGatherMs, 0.0, 1.0);
}

qreal InkFlow::clusterBreath() const {
    return m_clusterAngle;
}

qreal InkFlow::flow() const {
    // There is always some, because ink that stopped moving would be a
    // picture of ink rather than ink. A quiet passage thins out and drifts;
    // it does not freeze.
    const qreal answering =
        kSlowestFlow + (1.0 - kSlowestFlow) * std::clamp(m_low * 0.8 + m_burst * 0.4, 0.0, 1.0);

    // Held sound runs slow and struck sound runs on. A pad is long wavy
    // strands drifting; a drum kit is the same ink hurried along.
    const qreal texture = 0.75 + 0.55 * std::clamp(m_character, 0.0, 1.0);

    // A swell gathers speed as it climbs, and a drop arrives at a run.
    const qreal climbing = 1.0 + 0.8 * std::clamp(m_buildUp, 0.0, 1.0) + 1.6 * m_drop;

    // The floor is a floor. Held sound slows the flow right down, and the
    // one thing it is not allowed to do is stop it: ink that stopped moving
    // would be a picture of ink, and that is true of a pad as much as of a
    // pause.
    const qreal shaped = std::max(kSlowestFlow, answering * texture) * climbing;

    // Slowed as the ink gathers, so the cluster settles rather than
    // churning.
    return m_settings.flowSpeed * shaped * (1.0 - 0.75 * settle());
}

qreal InkFlow::turbulence() const {
    return m_settings.turbulence * (0.35 + 0.9 * std::clamp(m_middle, 0.0, 1.0));
}

qreal InkFlow::detail() const {
    return std::clamp(m_high, 0.0, 1.0);
}

qreal InkFlow::low() const {
    return std::clamp(m_low, 0.0, 1.0);
}

qreal InkFlow::middle() const {
    return std::clamp(m_middle, 0.0, 1.0);
}

qreal InkFlow::high() const {
    return std::clamp(m_high, 0.0, 1.0);
}

QPointF InkFlow::core() const {
    // Anchored. Where the core sits is a thing the person who made the look
    // decided, and nothing the music does moves it: the core is what the
    // eye settles on, and a core that slides about for no reason anybody
    // can hear is one the eye keeps having to find again.
    const QPointF anchor(m_settings.coreX, m_settings.coreY);

    if (m_settings.coreDrift <= 0.0) {
        return anchor;
    }

    // Unless it was asked for. Two circles of nearly the same speed, so it
    // wanders rather than going round and round.
    const qreal turn = 2.0 * std::numbers::pi * m_coreAngle;
    const qreal reach = kCoreReach * std::clamp<qreal>(m_settings.coreDrift, 0.0, 2.0);

    return anchor + QPointF(reach * (std::cos(turn) * 0.7 + std::cos(turn * 1.7) * 0.3),
                            reach * (std::sin(turn * 1.3) * 0.6 + std::sin(turn * 0.6) * 0.4));
}

qreal InkFlow::coreSqueeze() const {
    // A swell draws the core in and a quiet passage lets it sit. Both are
    // small: this is the core answering, not the core performing.
    return kCoreSqueeze * std::clamp(m_buildUp, 0.0, 1.0);
}

qreal InkFlow::coreStretch() const {
    // And the beat and the drop open it out again. The drop counts for
    // more, because a drop is the one moment the whole thing is allowed to
    // come apart.
    return kCoreSqueeze * std::clamp(0.6 * m_pulse + 1.4 * m_drop, 0.0, 1.0);
}

qreal InkFlow::intensity() const {
    return m_intensity;
}

qreal InkFlow::character() const {
    return m_character;
}

qreal InkFlow::buildUp() const {
    return m_buildUp;
}

qreal InkFlow::drop() const {
    return m_drop;
}

qreal InkFlow::secondary() const {
    return m_secondary * std::clamp(m_settings.secondaryStrength, 0.0, 1.0);
}

qreal InkFlow::secondaryEpoch() const {
    return m_secondaryEpoch;
}

bool InkFlow::isSilent() const {
    return m_silent;
}

qreal InkFlow::travelled() const {
    return m_travelled;
}

bool InkFlow::isAtRest() const {
    // Playing, it is carried by the music; paused or stopped, it is a dot
    // breathing at the core. Neither is a picture that can be left alone.
    return false;
}

}  // namespace lw::style
