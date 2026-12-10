#include "style/concert_lights.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::style {
namespace {

// Under this much, whatever the music left behind has gone.
constexpr qreal kQuiet = 0.004;

// The longest step a spring is moved on by in one go. A spring stepped a
// tenth of a second at once overshoots or flies off; stepped in slices this
// thin it does what the equation says.
constexpr qreal kSpringSliceMs = 4.0;

// A beat is a beat when it lands at least this hard, and lands rather than
// lingers: a rise of this much over what was heard the frame before.
constexpr qreal kBeatFrom = 0.3;
constexpr qreal kBeatRise = 0.15;

// A drop is called when the music's own drop rises past this from below it.
// The music state holds a drop for a breath and does not call another until
// the music has calmed down, so this is its arrival rather than its level.
constexpr qreal kDropFrom = 0.15;

// How far the heads are thrown open after they have been brought in, as a
// share of the way they were drawn together.
constexpr qreal kFanOpen = 0.8;

[[nodiscard]] qreal towards(qreal held, qreal wanted, int overMs, int elapsedMs) {
    if (overMs <= 0) {
        return wanted;
    }

    const qreal step = 1.0 - std::exp(-static_cast<double>(elapsedMs) / (overMs / 3.0));
    const qreal moved = held + (wanted - held) * step;

    // Arrived rather than nearly arrived: a value that only ever gets
    // closer is a rig that is never at rest.
    return std::abs(wanted - moved) < kQuiet ? wanted : moved;
}

// Taken whole on the way up and let go of on the way down. A beat has to be
// on screen in the frame it was heard, so the attack is not followed at all.
[[nodiscard]] qreal followed(qreal held, qreal heard, int downMs, int elapsedMs) {
    if (heard >= held) {
        return heard;
    }

    const qreal moved = towards(held, heard, downMs, elapsedMs);
    return moved < kQuiet ? 0.0 : moved;
}

// A critically damped spring, moved on by that long: as fast as it can get
// there without going past. Settles to within a few per cent of where it is
// going in about `settleMs`.
void sprung(qreal& at, qreal& speed, qreal wanted, int settleMs, int elapsedMs) {
    const qreal stiffness = 4.7 / (std::max(1, settleMs) / 1000.0);

    qreal left = elapsedMs;
    while (left > 0.0) {
        const qreal slice = std::min(left, kSpringSliceMs) / 1000.0;
        const qreal pull = stiffness * stiffness * (wanted - at) - 2.0 * stiffness * speed;

        speed += pull * slice;
        at += speed * slice;
        left -= kSpringSliceMs;
    }

    if (std::abs(wanted - at) < 0.0005 && std::abs(speed) < 0.005) {
        at = wanted;
        speed = 0.0;
    }
}

[[nodiscard]] qreal mixed(qreal from, qreal to, qreal share) {
    return from + (to - from) * share;
}

}  // namespace

QString nameOfLightPalette(LightPalette palette) {
    switch (palette) {
    case LightPalette::Cool:
        return QStringLiteral("cool");
    case LightPalette::Warm:
        return QStringLiteral("warm");
    case LightPalette::Mono:
        return QStringLiteral("mono");
    case LightPalette::Auto:
        break;
    }

    return QStringLiteral("auto");
}

LightPalette lightPaletteFromName(const QString& name) {
    if (name == QStringLiteral("cool")) {
        return LightPalette::Cool;
    }
    if (name == QStringLiteral("warm")) {
        return LightPalette::Warm;
    }
    if (name == QStringLiteral("mono")) {
        return LightPalette::Mono;
    }

    return LightPalette::Auto;
}

bool LightSettings::isUsable() const {
    return beams >= 1 && beams <= ConcertLights::kMostBeams && sweepSpeed >= 0.0 &&
           flashStrength >= 0.0 && monoColor.isValid();
}

ConcertLights::ConcertLights() = default;

void ConcertLights::configure(const LightSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    m_settings = settings;
    m_settings.flashStrength = std::clamp<qreal>(m_settings.flashStrength, 0.0, 1.0);

    // Turned off is off at once, not at the end of the flash already
    // burning.
    if (!m_settings.flashes) {
        m_flash = 0.0;
    }

    m_nextHead %= m_settings.beams;
}

LightSettings ConcertLights::settings() const {
    return m_settings;
}

void ConcertLights::reset() {
    const LightSettings kept = m_settings;
    *this = ConcertLights();
    m_settings = kept;
}

void ConcertLights::advance(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    const qreal seconds = elapsedMs / 1000.0;

    const qreal heardLow = active ? std::clamp<qreal>(frame.bass, 0.0, 1.0) : 0.0;
    const qreal heardMiddle = active ? std::clamp<qreal>(frame.mid, 0.0, 1.0) : 0.0;
    const qreal heardHigh = active ? std::clamp<qreal>(frame.treble, 0.0, 1.0) : 0.0;
    const qreal heardBeat = active ? std::clamp<qreal>(frame.beatStrength, 0.0, 1.0) : 0.0;
    const core::MusicState heard = active ? frame.music : core::MusicState{};

    m_fed = active && (heardLow > kQuiet || heardMiddle > kQuiet || heardHigh > kQuiet ||
                       heardBeat > kQuiet);

    // Playing is either the music state saying so or something actually
    // being heard: a source that measures levels and beats but no music
    // state is still a song playing.
    const bool playing = active && (!heard.silent || m_fed);

    // --- the rig coming up and going down ---------------------------------

    m_presence = towards(
        m_presence, playing ? 1.0 : 0.0, playing ? kComesUpMs : kGoesDownMs, elapsedMs);

    // --- what was heard, followed -----------------------------------------

    m_low = followed(m_low, heardLow, kWashFallsMs, elapsedMs);
    m_middle = followed(m_middle, heardMiddle, kWashFallsMs, elapsedMs);
    m_beat = followed(m_beat, heardBeat, kKickFallsMs, elapsedMs);

    // The slow states, smoothed on the way in so that a song starting or
    // stopping is the rig changing its mind over half a second rather than
    // between two frames.
    m_intensity =
        towards(m_intensity, std::clamp<qreal>(heard.intensity, 0.0, 1.0), 500, elapsedMs);
    m_character =
        towards(m_character, std::clamp<qreal>(heard.character, 0.0, 1.0), 500, elapsedMs);
    m_buildUp = towards(m_buildUp, std::clamp<qreal>(heard.buildUp, 0.0, 1.0), 500, elapsedMs);

    // The drop is not smoothed in: it lands whole on the frame it is heard.
    const qreal heardDrop = std::clamp<qreal>(heard.drop, 0.0, 1.0);
    const bool dropped = heardDrop > kDropFrom && m_lastDropHeard <= kDropFrom;
    m_lastDropHeard = heardDrop;
    m_drop = followed(m_drop, heardDrop, kDropFallsMs, elapsedMs);

    // A beat is the moment it lands, not the level it decays from.
    const bool beatStruck = heardBeat >= kBeatFrom && heardBeat > m_lastBeatHeard + kBeatRise;
    m_lastBeatHeard = heardBeat;

    // Where the drums are told apart, each has its own part in the rig;
    // where they are not, the beat does everything, as it always did.
    m_drums.hear(frame, active, seconds);
    const bool struck =
        m_drums.apart ? (m_drums.kickLanded || m_drums.snareLanded) : beatStruck;

    m_snare = followed(m_snare, m_drums.snare, kKickFallsMs, elapsedMs);
    m_hat = followed(m_hat, m_drums.hat, kHatFallsMs, elapsedMs);

    // --- the palette ------------------------------------------------------

    // Calm is cool and energetic is warm, and a drop pushes it the rest of
    // the way. Nothing playing is the coolest it goes.
    const qreal warmthWanted =
        std::clamp(0.8 * m_intensity + 0.3 * m_character + 0.5 * m_drop - 0.15, 0.0, 1.0) *
        m_presence;
    m_warmth = towards(m_warmth, warmthWanted, kPaletteMs, elapsedMs);

    // --- the heads --------------------------------------------------------

    // The sweep, which never stops while the rig is drawn: slower at idle,
    // and hurried by a build-up so that the climb is seen as well as heard.
    const qreal pace = mixed(kIdleSweep, 1.0, m_presence) * (1.0 + kBuildUpHurries * m_buildUp);
    m_sweep += m_settings.sweepSpeed * kSweepTurnsPerSecond * pace * seconds;

    // Kept small, so that the sine it feeds never loses its precision
    // however long the desktop has been up.
    m_sweep = std::fmod(m_sweep, 4096.0);

    if (playing && (m_drums.apart ? m_drums.kickLanded : beatStruck)) {
        throwHeads(m_drums.apart ? m_drums.kick : heardBeat);
    }

    const int count = m_settings.beams;
    for (int index = 0; index < kMostBeams; ++index) {
        Head& head = m_heads[static_cast<size_t>(index)];

        // Nothing playing sends every head home; a head that is not in the
        // rig any more goes home too, so it is where it belongs if it comes
        // back.
        if (!playing || index >= count) {
            head.snapTo = 0.0;
        }

        sprung(head.snap, head.snapSpeed, head.snapTo, kSnapMs, elapsedMs);
        head.kick = followed(head.kick, 0.0, kKickFallsMs, elapsedMs);
    }

    // --- the drop: in onto one point, then thrown open --------------------

    if (dropped && playing) {
        m_sinceDropMs = 0.0;
        m_flashesThisDrop = 0;
    } else if (m_sinceDropMs >= 0.0) {
        m_sinceDropMs += elapsedMs;
    }

    qreal gatherWanted = 0.0;
    if (m_sinceDropMs >= 0.0) {
        if (m_sinceDropMs < kGatherForMs) {
            gatherWanted = 1.0;
        } else if (m_sinceDropMs < kGatherForMs + kFanForMs) {
            gatherWanted = -kFanOpen;
        } else {
            m_sinceDropMs = -1.0;
        }
    }

    // Brought in quickly, which is what makes it read as a hit; the rest of
    // the gesture is the spring's own pace.
    sprung(m_gather, m_gatherSpeed, gatherWanted, kGatherForMs, elapsedMs);

    // --- the blinder ------------------------------------------------------

    m_sinceFlashMs = std::min<qreal>(m_sinceFlashMs + elapsedMs, 60000.0);
    m_flash = followed(m_flash, 0.0, kFlashFallsMs, elapsedMs);

    // Only ever on a drop: the hit itself, and a few of the beats straight
    // after it. Never on an ordinary beat, however hard.
    const bool inTheDrop = m_sinceDropMs >= 0.0 && m_sinceDropMs < kGatherForMs + kFanForMs;
    const bool asked = (dropped && playing) ||
                       (struck && inTheDrop && m_flashesThisDrop < kFlashesPerDrop);

    // And never more often than the guideline allows, whatever asked.
    if (asked && m_settings.flashes && m_settings.flashStrength > 0.0 &&
        m_sinceFlashMs >= kFlashApartMs) {
        m_flash = 1.0;
        m_sinceFlashMs = 0.0;
        ++m_flashesStarted;

        if (!dropped) {
            ++m_flashesThisDrop;
        }
    }

    // --- the spot and the haze --------------------------------------------

    // Followed whether or not the spot is on, so that turning it on shows
    // it where it would have been rather than fading it up from nothing.
    m_spot = towards(m_spot, mixed(kIdleSpot, 0.7 + 0.25 * m_middle, m_presence), 600, elapsedMs);

    m_haze += (kHazePerSecond + kHazeFromMusic * m_middle * m_presence) * seconds;
    m_haze = std::fmod(m_haze, 4096.0);
}

void ConcertLights::throwHeads(qreal strength) {
    const int count = m_settings.beams;

    // The heads are moved in mirrored pairs, the outermost two together and
    // so on inwards, each thrown the opposite way to its partner. That is
    // how a rig is programmed: a symmetric look reads as a lighting cue,
    // where every head going its own way reads as a fault.
    const int pairs = (count + 1) / 2;

    // A hard beat moves the whole rig; an ordinary one moves half of it,
    // taking turns, so that the beams answer the drum without the whole
    // ceiling twitching on every one.
    const int moved = strength > 0.75 ? pairs : std::max(1, (pairs + 1) / 2);

    for (int taken = 0; taken < moved; ++taken) {
        const int pair = m_nextHead % pairs;
        Head& head = m_heads[static_cast<size_t>(pair)];
        Head& partner = m_heads[static_cast<size_t>(count - 1 - pair)];

        // Somewhere new, and visibly so: a head thrown to almost where it
        // already was is a beat nobody sees.
        qreal to = (nextRandom() * 2.0 - 1.0) * kSnapReach;
        if (std::abs(to - head.snapTo) < kSnapReach * 0.4) {
            to = head.snapTo > 0.0 ? -std::abs(to) - kSnapReach * 0.3
                                   : std::abs(to) + kSnapReach * 0.3;
            to = std::clamp(to, -kSnapReach, kSnapReach);
        }

        head.snapTo = to;
        head.kick = std::max(head.kick, strength);

        // The middle head of an odd rig is its own partner.
        if (&partner != &head) {
            partner.snapTo = -to;
            partner.kick = std::max(partner.kick, strength);
        }

        m_nextHead = (pair + 1) % pairs;
    }
}

qreal ConcertLights::nextRandom() {
    // A generator of our own with a seed that never changes, so that a rig
    // answers the same song the same way twice and a test can rely on it.
    m_random ^= m_random << 13U;
    m_random ^= m_random >> 17U;
    m_random ^= m_random << 5U;

    return static_cast<qreal>(m_random % 100000U) / 100000.0;
}

int ConcertLights::beamCount() const {
    return m_settings.beams;
}

qreal ConcertLights::originX(int beam) const {
    const int count = m_settings.beams;
    const bool sides = count >= 6;

    if (sides && beam == 0) {
        return -0.01;
    }
    if (sides && beam == count - 1) {
        return 1.01;
    }

    const int along = sides ? beam - 1 : beam;
    const int onTop = sides ? count - 2 : count;

    if (onTop <= 1) {
        return 0.5;
    }

    return 0.1 + 0.8 * along / (onTop - 1);
}

qreal ConcertLights::originY(int beam) const {
    const int count = m_settings.beams;
    const bool side = count >= 6 && (beam == 0 || beam == count - 1);

    // Just above the top edge, so the fixture itself is never on screen:
    // what is seen is the light coming out of it.
    return side ? 0.16 : -0.03;
}

qreal ConcertLights::homeOf(int beam) const {
    const int count = m_settings.beams;

    if (count >= 6 && beam == 0) {
        return 1.05;
    }
    if (count >= 6 && beam == count - 1) {
        return -1.05;
    }

    // Leaning in a little, the way a rig is focused on the stage rather
    // than straight down at the floor in front of each fixture.
    return (0.5 - originX(beam)) * 0.7;
}

qreal ConcertLights::sweepOf(int beam) const {
    const int count = m_settings.beams;
    const bool side = count >= 6 && (beam == 0 || beam == count - 1);

    // Mirrored about the middle of the rig: each head sweeps as its partner
    // on the other side does, the other way round, so the rig opens and
    // closes and crosses over itself rather than swinging as one bar of
    // light. Each pair at its own pace, so the pattern never repeats.
    const int pair = std::min(beam, count - 1 - beam);
    const qreal way = (beam < count - 1 - beam) ? 1.0 : -1.0;
    const qreal pace = 1.0 + 0.23 * pair;
    const qreal turn = m_sweep * pace + 0.29 * pair;

    return way * kSweepReach * (side ? 0.6 : 1.0) * std::sin(2.0 * std::numbers::pi * turn);
}

qreal ConcertLights::aim(int beam) const {
    if (beam < 0 || beam >= m_settings.beams) {
        return 0.0;
    }

    return homeOf(beam) + sweepOf(beam) + m_heads[static_cast<size_t>(beam)].snap;
}

qreal ConcertLights::level(int beam) const {
    if (beam < 0 || beam >= m_settings.beams) {
        return 0.0;
    }

    const Head& head = m_heads[static_cast<size_t>(beam)];

    // A floor that the song's loudness raises, a little of the bass under
    // it, and the beat on top of that: the heads it moved hardest, the rest
    // a little. A drop is brightest of all.
    const qreal music = 0.45 + 0.3 * m_intensity + 0.15 * m_low + 0.2 * m_beat + 0.45 * m_drop +
                        0.55 * head.kick + 0.18 * m_hat;

    qreal lit = m_presence * music;

    // The one head left burning with nothing playing.
    if (beam == m_settings.beams / 2) {
        lit = std::max(lit, kIdleLevel);
    }

    return std::clamp(lit, 0.0, 1.6);
}

QColor ConcertLights::beamColor(int beam) const {
    // Spread round the palette by the golden ratio, so that neighbours are
    // never the same colour however many heads there are.
    const qreal slot = std::fmod(0.17 + beam * 0.618034, 1.0);

    // Paler when cool and deeper when warm: blue light through smoke reads
    // as cold and clean, and amber and red only read as amber and red if
    // they are given their full depth.
    return colourAt(slot, mixed(0.55, 0.85, paletteWarmth()));
}

QList<qreal> ConcertLights::beamList() const {
    QList<qreal> numbers;
    numbers.reserve(m_settings.beams * kNumbersPerBeam);

    for (int beam = 0; beam < m_settings.beams; ++beam) {
        const QColor colour = beamColor(beam);

        numbers.append(originX(beam));
        numbers.append(originY(beam));
        numbers.append(aim(beam));
        numbers.append(level(beam));
        numbers.append(colour.redF());
        numbers.append(colour.greenF());
        numbers.append(colour.blueF());
    }

    return numbers;
}

qreal ConcertLights::gather() const {
    return m_gather;
}

qreal ConcertLights::wash() const {
    // A little left at idle, so that a paused song is a dim stage rather
    // than a black screen; the bass on top of that while one plays.
    const qreal playing = 0.3 + 0.7 * m_low + 0.3 * m_drop + 0.45 * m_snare;
    return std::clamp(mixed(0.1, playing, m_presence), 0.0, 1.3);
}

QColor ConcertLights::washColor() const {
    return colourAt(0.0, 0.85);
}

qreal ConcertLights::spot() const {
    return m_settings.followSpot ? m_spot : 0.0;
}

QColor ConcertLights::spotColor() const {
    // A follow-spot is white with a gel in it, not a coloured beam: the
    // words have to be readable in it.
    const QColor tint = colourAt(0.5, 0.35);
    return QColor::fromRgbF(static_cast<float>(mixed(1.0, tint.redF(), 0.3)),
                            static_cast<float>(mixed(0.97, tint.greenF(), 0.3)),
                            static_cast<float>(mixed(0.92, tint.blueF(), 0.3)));
}

qreal ConcertLights::flash() const {
    if (!m_settings.flashes) {
        return 0.0;
    }

    return std::clamp(m_flash, 0.0, 1.0) * m_settings.flashStrength * kFlashCeiling;
}

int ConcertLights::flashesStarted() const {
    return m_flashesStarted;
}

qreal ConcertLights::hazeTravelled() const {
    return m_haze;
}

qreal ConcertLights::warmth() const {
    return paletteWarmth();
}

qreal ConcertLights::presence() const {
    return m_presence;
}

qreal ConcertLights::paletteWarmth() const {
    switch (m_settings.palette) {
    case LightPalette::Cool:
        return 0.0;
    case LightPalette::Warm:
        return 1.0;
    case LightPalette::Mono:
    case LightPalette::Auto:
        break;
    }

    return m_warmth;
}

QColor ConcertLights::colourAt(qreal slot, qreal saturation) const {
    if (m_settings.palette == LightPalette::Mono) {
        // One colour, with the heads a little apart in how deep it is so
        // that they are still several lights rather than one.
        const QColor base = m_settings.monoColor.toHsv();
        const qreal hue = std::max<qreal>(0.0, base.hsvHueF());
        const qreal deep = std::clamp<qreal>(base.hsvSaturationF() * (0.75 + 0.5 * slot), 0.0, 1.0);

        return QColor::fromHsvF(static_cast<float>(hue),
                                static_cast<float>(std::min(deep, saturation + 0.3)),
                                1.0F);
    }

    // From blues into violets when it is cool, and from magenta through red
    // to amber when it is warm. The way between them runs up through the
    // purples rather than across the grey middle a blend of blue and amber
    // would pass through.
    const qreal cool = 0.6 + 0.16 * slot;
    const qreal warm = 0.9 + 0.2 * slot;
    const qreal hue = std::fmod(mixed(cool, warm, paletteWarmth()), 1.0);

    return QColor::fromHsvF(static_cast<float>(hue), static_cast<float>(saturation), 1.0F);
}

bool ConcertLights::isAtRest() const {
    if (m_fed || m_presence > 0.0 || m_low > 0.0 || m_middle > 0.0 || m_beat > 0.0 ||
        m_snare > 0.0 || m_hat > 0.0 ||
        m_drop > 0.0 || m_flash > 0.0 || m_sinceDropMs >= 0.0 || m_gather != 0.0 ||
        m_gatherSpeed != 0.0 || m_warmth > 0.0 || m_intensity > 0.0 || m_buildUp > 0.0 ||
        m_character > 0.0) {
        return false;
    }

    // The spot settles on its idle rather than on nothing, so it is asked
    // whether it has arrived rather than whether it is out.
    if (m_spot != kIdleSpot) {
        return false;
    }

    return std::all_of(m_heads.cbegin(), m_heads.cend(), [](const Head& head) {
        return head.snap == 0.0 && head.snapSpeed == 0.0 && head.snapTo == 0.0 &&
               head.kick <= 0.0;
    });
}

}  // namespace lw::style
