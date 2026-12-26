#pragma once

#include "audio/music_state_analyser.h"
#include "core/i_rhythm_source.h"

#include <QTimer>
#include <QtGlobal>

namespace lw::audio {

// A beat that is not there.
//
// The editor's preview has to move while somebody is designing with it, and
// what is playing at that moment is usually nothing. This invents a steady
// pulse and a spectrum that rolls under it, so that an effect bound to the
// music can be judged in a quiet room.
//
// It is the same interface as the real thing, so nothing downstream knows
// which of the two it is bound to.
class SimulatedRhythmSource final : public core::IRhythmSource {
    Q_OBJECT

public:
    explicit SimulatedRhythmSource(QObject* parent = nullptr);

    // A tempo somebody can tap along to, and the one most dance music is
    // near enough to.
    static constexpr qreal kDefaultBpm = 120.0;

    [[nodiscard]] qreal bpm() const;
    void setBpm(qreal bpm);

    [[nodiscard]] int binCount() const;
    void setBinCount(int count);

    [[nodiscard]] bool isRunning() const;
    void setRunning(bool running);

    // Stays at the moment it has got to: what was last heard goes on being
    // heard, for a picture of it.
    void hold();

    void setMusicStateSettings(const MusicStateSettings& settings);

    // Moves the pretence on by that much. The timer calls this; a test calls
    // it instead, which is what makes a pretend beat something that can be
    // measured rather than waited for.
    void advance(qint64 elapsedMs);

private:
    QTimer m_timer;

    qreal m_bpm = kDefaultBpm;
    int m_binCount = 32;

    // How far through the music it pretends to be, and which beat that
    // lands in. Counting beats rather than milliseconds is what keeps one
    // beat from being announced twice at a slow tempo.
    qint64 m_elapsedMs = 0;
    qint64 m_lastBeat = -1;

    // The pretence goes through the same analyser the real sound does, so
    // the editor's preview is driven by the thing being shipped rather than
    // by a second guess at it.
    MusicStateAnalyser m_music;
};

}  // namespace lw::audio
