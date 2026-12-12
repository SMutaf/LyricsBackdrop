#pragma once

#include "audio/audio_analyser.h"
#include "audio/music_state_analyser.h"
#include "core/i_rhythm_source.h"

#include <QList>
#include <QString>
#include <QtGlobal>

#include <random>

namespace lw::tools {

// A piece of music with nothing in it but structure.
//
// Five sections, each of them the thing it is named after and nothing else:
// a held pad, a swell, the floor falling in, a steady rhythmic passage, and
// then nothing. The boundaries are written down rather than detected, which
// is the whole point -- a detector can only be judged against a track whose
// answers are known before it is run.
//
// It makes actual sound. Earlier it handed over band levels directly, which
// tested the music state and nothing underneath it; now it synthesises
// samples and puts them through the real analyser, so what a run of it
// exercises is the transform, the bands, the beat, the volume knob being
// taken out and the music state, in that order and all at once.
enum class Section {
    Pad,
    BuildUp,
    Drop,
    Rhythm,
    Silence,
};

[[nodiscard]] QString nameOfSection(Section section);

// What a section is, and how long it lasts.
struct Part {
    Section section = Section::Pad;
    int forMs = 0;
};

class TestTrack final : public core::IRhythmSource {
    Q_OBJECT

public:
    explicit TestTrack(QObject* parent = nullptr);

    // The sections, in order, and where each of them starts.
    [[nodiscard]] static QList<Part> parts();
    [[nodiscard]] static int startOfMs(int part);
    [[nodiscard]] static int lengthMs();

    // Which section is playing at that moment.
    [[nodiscard]] static Section sectionAtMs(int atMs);

    void setMusicStateSettings(const audio::MusicStateSettings& settings);
    void setInputGainSettings(const audio::InputGainSettings& settings);

    // How far the player's volume slider is down, from nothing playing to
    // all of it. Everything this makes is multiplied by it, which is what
    // a capture of the speakers hears.
    void setVolume(double volume);
    [[nodiscard]] double volume() const;

    // What the gain stage is multiplying by, for a run to report.
    [[nodiscard]] qreal gain() const;

    // Moves it on. Driven by whoever is drawing, like the pretend beat, so
    // that a run of it is the same every time.
    //
    // In fractions of a millisecond, because a sixtieth of a second is not
    // a whole number of them. Rounding it down costs two thirds of a
    // millisecond a frame, which is nothing until it is eight hundred of
    // them by the time the drop is meant to land and the track and whoever
    // is reading it no longer agree about where the sections are.
    void advance(qreal elapsedMs);

    [[nodiscard]] qreal elapsedMs() const;

    // Plays a recording instead of the written-out sections: a WAV of
    // 16-bit samples at 48 kHz, one channel or two. What a show looks like
    // to real music can only be seen with real music. False if it could
    // not be read.
    bool playFile(const QString& path);
    [[nodiscard]] bool playingFile() const;
    [[nodiscard]] int fileLengthMs() const;

private:
    [[nodiscard]] QList<float> soundFor(qreal toMs);

    audio::AudioAnalyser m_analyser;

    // Noise for the cymbals, from a seed that never changes, because a run
    // of this has to come out the same twice.
    std::mt19937 m_noise{20261105U};

    QList<float> m_file;
    qreal m_elapsedMs = 0.0;
    qint64 m_madeSamples = 0;

    double m_volume = 1.0;
};

}  // namespace lw::tools
