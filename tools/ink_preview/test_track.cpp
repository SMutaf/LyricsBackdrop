#include "test_track.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::tools {
namespace {

// How long each section is. Long enough that the analyser's own windows —
// a couple of seconds for "now", half a minute for "this song" — have
// something to work with, which is the same reason a listener needs more
// than a bar to tell a swell from a loud note.
constexpr int kPadMs = 12000;
constexpr int kBuildUpMs = 8000;
constexpr int kDropMs = 10000;
constexpr int kRhythmMs = 14000;
constexpr int kSilenceMs = 6000;

// The rhythmic passage, in beats a minute, and how much of a beat is left a
// sixth of a second later.
constexpr double kBpm = 124.0;
constexpr double kBeatHalfLifeMs = 150.0;

[[nodiscard]] double beatAt(double atMs, double bpm) {
    const double periodMs = 60000.0 / bpm;
    const double since = std::fmod(atMs, periodMs);
    const double accent = std::fmod(std::floor(atMs / periodMs), 4.0) < 0.5 ? 1.0 : 0.7;

    return accent * std::pow(0.5, since / kBeatHalfLifeMs);
}

[[nodiscard]] double slowly(double atMs, double overMs) {
    return 0.5 + 0.5 * std::sin(atMs / overMs * 2.0 * std::numbers::pi);
}

}  // namespace

QString nameOfSection(Section section) {
    switch (section) {
    case Section::Pad:
        return QStringLiteral("pad");
    case Section::BuildUp:
        return QStringLiteral("build-up");
    case Section::Drop:
        return QStringLiteral("drop");
    case Section::Rhythm:
        return QStringLiteral("rhythm");
    case Section::Silence:
        break;
    }

    return QStringLiteral("silence");
}

QList<Part> TestTrack::parts() {
    return {{Section::Pad, kPadMs},
            {Section::BuildUp, kBuildUpMs},
            {Section::Drop, kDropMs},
            {Section::Rhythm, kRhythmMs},
            {Section::Silence, kSilenceMs}};
}

int TestTrack::startOfMs(int part) {
    int at = 0;
    const QList<Part> all = parts();

    for (int which = 0; which < part && which < all.size(); ++which) {
        at += all.at(which).forMs;
    }

    return at;
}

int TestTrack::lengthMs() {
    return startOfMs(static_cast<int>(parts().size()));
}

Section TestTrack::sectionAtMs(int atMs) {
    int at = 0;
    for (const Part& part : parts()) {
        at += part.forMs;
        if (atMs < at) {
            return part.section;
        }
    }

    return Section::Silence;
}

TestTrack::TestTrack(QObject* parent) : IRhythmSource(parent) {
    setActive(true);
}

void TestTrack::setMusicStateSettings(const audio::MusicStateSettings& settings) {
    m_music.configure(settings);
}

qreal TestTrack::elapsedMs() const {
    return m_elapsedMs;
}

void TestTrack::advance(qreal elapsedMs) {
    if (elapsedMs <= 0.0) {
        return;
    }

    m_elapsedMs += elapsedMs;

    const double atMs = m_elapsedMs;
    const Section section = sectionAtMs(static_cast<int>(atMs));

    core::RhythmFrame made;
    made.tempoBpm = kBpm;

    double struck = 0.0;
    double jump = 0.0;

    switch (section) {
    case Section::Pad: {
        // Held. There is energy and it barely moves, which is the whole of
        // what makes a pad a pad to anything measuring it.
        const double swaying = slowly(atMs, 5200.0);

        made.bass = 0.20 + 0.06 * swaying;
        made.mid = 0.26 + 0.08 * slowly(atMs, 3700.0);
        made.treble = 0.10 + 0.04 * swaying;
        jump = 0.0012;
        break;
    }

    case Section::BuildUp: {
        // The same held sound climbing, with a little more movement in it
        // as it goes, which is what a swell actually does.
        const double along =
            std::clamp(static_cast<double>(atMs - startOfMs(1)) / kBuildUpMs, 0.0, 1.0);

        made.bass = 0.20 + 0.30 * along;
        made.mid = 0.26 + 0.26 * along;
        made.treble = 0.10 + 0.22 * along;
        jump = 0.0012 + 0.010 * along;
        break;
    }

    case Section::Drop: {
        // The floor falls in: a great deal more of everything, arriving in
        // hits, on one frame.
        struck = beatAt(atMs - startOfMs(2), kBpm);

        made.bass = std::clamp(0.55 + 0.40 * struck, 0.0, 1.0);
        made.mid = std::clamp(0.45 + 0.30 * struck, 0.0, 1.0);
        made.treble = std::clamp(0.40 + 0.35 * struck, 0.0, 1.0);
        jump = 0.09 + 0.30 * struck;
        break;
    }

    case Section::Rhythm: {
        // A steady rhythmic passage at a level the drop has already been
        // above. Nothing in here is a drop, and calling one would be worse
        // than never calling any.
        struck = beatAt(atMs - startOfMs(3), kBpm);

        made.bass = std::clamp(0.44 + 0.26 * struck, 0.0, 1.0);
        made.mid = std::clamp(0.36 + 0.18 * struck, 0.0, 1.0);
        made.treble = std::clamp(0.30 + 0.20 * struck, 0.0, 1.0);
        jump = 0.05 + 0.16 * struck;
        break;
    }

    case Section::Silence:
        break;
    }

    made.beatStrength = std::clamp(struck, 0.0, 1.0);

    const double periodMs = 60000.0 / kBpm;
    const qint64 beatNumber = static_cast<qint64>(std::floor(atMs / periodMs));
    const bool landed = struck > 0.5 && beatNumber != m_lastBeat;
    if (landed) {
        m_lastBeat = beatNumber;
    }

    made.tempoPhase = std::clamp(std::fmod(atMs, periodMs) / periodMs, 0.0, 1.0);

    // A spectrum that agrees with the bands, so anything reading it rather
    // than them sees the same music.
    QList<qreal> bins;
    bins.reserve(32);
    for (int index = 0; index < 32; ++index) {
        const double place = index / 31.0;
        const double band = place < 0.25 ? made.bass : (place < 0.7 ? made.mid : made.treble);
        bins.append(std::clamp(band * (1.1 - 0.4 * place), 0.0, 1.0));
    }
    made.bins = bins;
    made.binLowHz = 30.0;
    made.binHighHz = 16000.0;

    m_music.take(made.bass, made.mid, made.treble, jump, elapsedMs);
    made.music = m_music.state();

    setFrame(made);

    if (landed) {
        emit beat(made.beatStrength);
    }
}

}  // namespace lw::tools
