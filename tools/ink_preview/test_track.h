#pragma once

#include "audio/music_state_analyser.h"
#include "core/i_rhythm_source.h"

#include <QList>
#include <QString>
#include <QtGlobal>

namespace lw::tools {

// A piece of music with nothing in it but structure.
//
// Five sections, each of them the thing it is named after and nothing else:
// a held pad, a swell, the floor falling in, a steady rhythmic passage, and
// then nothing. The boundaries are written down rather than detected, which
// is the whole point — a detector can only be judged against a track whose
// answers are known before it is run.
//
// It produces band levels and spectral flux, which is what the real
// analysis hands over, and puts them through the same music-state analyser
// the real sound goes through. What is being tested is that analyser and
// everything downstream of it, not a second pretence at it.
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

private:
    audio::MusicStateAnalyser m_music;

    qreal m_elapsedMs = 0.0;
    qint64 m_lastBeat = -1;
};

}  // namespace lw::tools
