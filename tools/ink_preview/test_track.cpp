#include "test_track.h"

#include <QFile>

#include <algorithm>
#include <cstring>
#include <cmath>
#include <numbers>

namespace lw::tools {
namespace {

// How long each section is. Long enough that the analyser's own windows --
// a couple of seconds for "now", half a minute for "this song" -- have
// something to work with, which is the same reason a listener needs more
// than a bar to tell a swell from a loud note.
constexpr int kPadMs = 12000;
constexpr int kBuildUpMs = 8000;
constexpr int kDropMs = 10000;
constexpr int kRhythmMs = 14000;
constexpr int kSilenceMs = 6000;

constexpr int kSampleRate = 48000;

// The rhythmic passages, in beats a minute.
constexpr double kBpm = 124.0;

// How loud each section is before the volume slider gets at it. These are
// what the gain stage has to undo a slider on top of, so the span between
// them is the song's own dynamics and has to survive.
constexpr double kPadLoudness = 0.09;
constexpr double kBuildUpEnds = 0.20;
constexpr double kDropLoudness = 0.62;
constexpr double kRhythmLoudness = 0.27;

[[nodiscard]] double at(qint64 sample) {
    return static_cast<double>(sample) / kSampleRate;
}

[[nodiscard]] double sine(double seconds, double hz) {
    return std::sin(seconds * hz * 2.0 * std::numbers::pi);
}

// A held chord: a few low partials that barely move. What makes a pad a pad
// to anything measuring it is that the spectrum stays where it is.
[[nodiscard]] double pad(double seconds, double sway) {
    return 0.55 * sine(seconds, 110.0) + 0.30 * sine(seconds, 164.8) + 0.18 * sine(seconds, 220.0) +
           0.10 * sine(seconds, 329.6 + sway);
}

// A kick: a low sine falling in pitch, gone in a tenth of a second.
[[nodiscard]] double drumAt(double sinceBeat) {
    if (sinceBeat < 0.0 || sinceBeat > 0.14) {
        return 0.0;
    }

    const double fade = std::exp(-sinceBeat * 34.0);
    const double hz = 52.0 + 90.0 * std::exp(-sinceBeat * 60.0);

    return fade * sine(sinceBeat, hz);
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
    int when = 0;
    const QList<Part> all = parts();

    for (int which = 0; which < part && which < all.size(); ++which) {
        when += all.at(which).forMs;
    }

    return when;
}

int TestTrack::lengthMs() {
    return startOfMs(static_cast<int>(parts().size()));
}

Section TestTrack::sectionAtMs(int atMs) {
    int when = 0;
    for (const Part& part : parts()) {
        when += part.forMs;
        if (atMs < when) {
            return part.section;
        }
    }

    return Section::Silence;
}

TestTrack::TestTrack(QObject* parent) : IRhythmSource(parent) {
    setActive(true);

    connect(&m_analyser,
            &audio::AudioAnalyser::analysed,
            this,
            [this](const core::RhythmFrame& heard) { setFrame(heard); });

    connect(&m_analyser, &audio::AudioAnalyser::beatDetected, this, [this](qreal strength) {
        emit beat(strength);
    });
}

void TestTrack::setMusicStateSettings(const audio::MusicStateSettings& settings) {
    m_analyser.setMusicStateSettings(settings);
}

void TestTrack::setInputGainSettings(const audio::InputGainSettings& settings) {
    m_analyser.setInputGainSettings(settings);
}

void TestTrack::setVolume(double volume) {
    m_volume = std::clamp(volume, 0.0, 1.0);
}

double TestTrack::volume() const {
    return m_volume;
}

qreal TestTrack::gain() const {
    return m_analyser.inputGain();
}

qreal TestTrack::elapsedMs() const {
    return m_elapsedMs;
}

bool TestTrack::playFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray all = file.readAll();
    if (all.size() < 12 || !all.startsWith("RIFF") || all.mid(8, 4) != "WAVE") {
        return false;
    }
    int channels = 0;
    qsizetype at = 12;
    while (at + 8 <= all.size()) {
        const QByteArray id = all.mid(at, 4);
        quint32 size = 0;
        std::memcpy(&size, all.constData() + at + 4, 4);
        const qsizetype body = at + 8;
        if (id == "fmt " && size >= 16) {
            quint16 format = 0;
            quint16 count = 0;
            quint32 rate = 0;
            quint16 bits = 0;
            std::memcpy(&format, all.constData() + body, 2);
            std::memcpy(&count, all.constData() + body + 2, 2);
            std::memcpy(&rate, all.constData() + body + 4, 4);
            std::memcpy(&bits, all.constData() + body + 14, 2);
            if (format != 1 || bits != 16 || rate != kSampleRate || count < 1 || count > 2) {
                return false;
            }
            channels = count;
        } else if (id == "data" && channels > 0) {
            const qsizetype frames =
                std::min<qsizetype>(size, all.size() - body) / (2 * channels);
            m_file.clear();
            m_file.reserve(frames);
            for (qsizetype frame = 0; frame < frames; ++frame) {
                float sum = 0.0F;
                for (int channel = 0; channel < channels; ++channel) {
                    qint16 sample = 0;
                    std::memcpy(&sample, all.constData() + body + (frame * channels + channel) * 2, 2);
                    sum += static_cast<float>(sample) / 32768.0F;
                }
                m_file.append(sum / static_cast<float>(channels));
            }
            return !m_file.isEmpty();
        }
        at = body + size + (size & 1U);
    }
    return false;
}

bool TestTrack::playingFile() const {
    return !m_file.isEmpty();
}

int TestTrack::fileLengthMs() const {
    return static_cast<int>(static_cast<qint64>(m_file.size()) * 1000 / kSampleRate);
}

QList<float> TestTrack::soundFor(qreal toMs) {
    const qint64 upTo = static_cast<qint64>(toMs * kSampleRate / 1000.0);
    if (!m_file.isEmpty()) {
        QList<float> heard;
        for (qint64 sample = m_madeSamples; sample < upTo; ++sample) {
            heard.append(sample < m_file.size()
                             ? static_cast<float>(std::clamp(m_file.at(sample) * m_volume, -1.0, 1.0))
                             : 0.0F);
        }
        m_madeSamples = upTo;
        return heard;
    }

    QList<float> made;
    made.reserve(static_cast<qsizetype>(upTo - m_madeSamples));

    std::uniform_real_distribution<double> hiss(-1.0, 1.0);

    const double beatSeconds = 60.0 / kBpm;

    for (qint64 sample = m_madeSamples; sample < upTo; ++sample) {
        const double seconds = at(sample);
        const double atMs = seconds * 1000.0;
        const Section section = sectionAtMs(static_cast<int>(atMs));

        const double sinceBeat = std::fmod(seconds, beatSeconds);
        const double onTheFour =
            std::fmod(std::floor(seconds / beatSeconds), 4.0) < 0.5 ? 1.0 : 0.76;

        double value = 0.0;

        switch (section) {
        case Section::Pad:
            value = kPadLoudness * pad(seconds, 4.0 * sine(seconds, 0.19));
            break;

        case Section::BuildUp: {
            // The same held sound climbing, with a riser over it. Loud
            // enough to be a swell and well short of what follows it: a
            // build-up that reaches the drop's level is a build-up with
            // nothing to build to.
            const double along = std::clamp((atMs - startOfMs(1)) / kBuildUpMs, 0.0, 1.0);

            const double loud = kPadLoudness + (kBuildUpEnds - kPadLoudness) * along;
            const double riser = 0.35 * along * sine(seconds, 400.0 + 900.0 * along);

            value = loud * (pad(seconds, 6.0 * along) + riser);
            break;
        }

        case Section::Drop:
            // The floor falls in: a sub-bass under the chord, a kick on
            // every beat and a cymbal with it.
            //
            // The sub matters. A drop made of transients alone is louder
            // to a meter and quieter to a spectrum, because a hit spreads
            // its energy across every bin and a held note piles it into
            // one -- so a drop with nothing sustained in it reads as less
            // than the swell before it, which is the opposite of a drop.
            value =
                kDropLoudness * (0.85 * sine(seconds, 55.0) + 0.45 * pad(seconds, 2.0) +
                                 1.1 * onTheFour * drumAt(sinceBeat) +
                                 0.35 * onTheFour * std::exp(-sinceBeat * 26.0) * hiss(m_noise));
            break;

        case Section::Rhythm:
            // The same ingredients at a level the drop has already been
            // well above.
            value =
                kRhythmLoudness * (0.5 * sine(seconds, 55.0) + 0.45 * pad(seconds, 1.0) +
                                   1.0 * onTheFour * drumAt(sinceBeat) +
                                   0.28 * onTheFour * std::exp(-sinceBeat * 30.0) * hiss(m_noise));
            break;

        case Section::Silence:
            break;
        }

        made.append(static_cast<float>(std::clamp(value * m_volume, -1.0, 1.0)));
    }

    m_madeSamples = upTo;
    return made;
}

void TestTrack::advance(qreal elapsedMs) {
    if (elapsedMs <= 0.0) {
        return;
    }

    m_elapsedMs += elapsedMs;

    // From wherever the last block ended to here, so that no sample is
    // ever made twice or skipped however the frames fall.
    const QList<float> sound = soundFor(m_elapsedMs);
    if (!sound.isEmpty()) {
        m_analyser.takeSamples(sound, kSampleRate);
    }
}

}  // namespace lw::tools
