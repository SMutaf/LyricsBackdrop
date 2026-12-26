#pragma once

#include "core/lyrics_document.h"
#include "core/track_info.h"

#include <QObject>
#include <QTimer>
#include <QtGlobal>

namespace lw::core {

class IOffsetProvider;
struct LyricsResult;
class PlaybackClock;

// Decides which lyric line is the current one, and says so exactly when it
// changes.
//
// It never ticks. Having found the active line, it works out when the next one
// is due and sleeps until then with a single shot timer, so between two lines
// the application does nothing at all. Anything that invalidates that
// calculation cancels the timer and schedules it again: a pause, a seek, a
// fresh position sample, a changed offset or new lyrics.
//
// Plain lyrics have no timestamps, so they are published once and never
// scheduled.
class SyncEngine : public QObject {
    Q_OBJECT

public:
    // Lines are made active slightly early so the scroll animation in the
    // view finishes at the moment the line is actually sung.
    static constexpr int kDefaultLeadTimeMs = 150;

    // The index reported while no line is current yet, which is the case
    // before the first timestamp of a song.
    static constexpr int kNoLine = -1;

    // How far before the current line the song may be put without the line
    // before it coming back: a player putting itself right, which would make
    // the words go back and forth.
    static constexpr qint64 kPutRightMs = 500;

    // The playback clock must outlive this object.
    explicit SyncEngine(PlaybackClock& playbackClock, QObject* parent = nullptr);

    // Optional. Without a provider the lyric timestamps are used as they are.
    // The engine observes the provider and does not own it.
    void setOffsetProvider(IOffsetProvider* provider);

    [[nodiscard]] int leadTimeMs() const;
    void setLeadTimeMs(int leadTimeMs);

    // The track the lyrics belong to. It is only needed so that offsets can be
    // resolved per track. Setting it drops the current lyrics without
    // reporting them as unavailable, because a lookup is presumably on its
    // way.
    void setTrack(const TrackInfo& track);
    [[nodiscard]] const TrackInfo& track() const;

    // Publishes a lookup result: ready when it holds lyrics, unavailable when
    // it does not.
    void setLyrics(const LyricsResult& result);

    // Reports the current lyrics as unavailable and stops scheduling.
    void clearLyrics();

    [[nodiscard]] const LyricsDocument& document() const;
    [[nodiscard]] int activeLineIndex() const;

    // How far ahead of the song the words are shown, in milliseconds: the
    // lead time, less however much later the user has asked for them. Below
    // nought where they are shown behind it. A view that shows words as they
    // are sung adds this to where the song is.
    [[nodiscard]] qint64 aheadMs() const;

    // Milliseconds until the engine next intends to wake up, or -1 when
    // nothing is scheduled. Idle time between lines is the whole point of the
    // design, so it is observable.
    [[nodiscard]] qint64 msUntilNextLine() const;

signals:
    void lyricsReady(const lw::core::LyricsDocument& document);
    void lyricsUnavailable();
    void activeLineChanged(int index);
    void aheadChanged(qint64 aheadMs);

private:
    void reschedule();

    // The same, and where only the player's word has moved the song, a little
    // back does not change the line.
    void follow(bool keepLine);
    void setActiveLineIndex(int index);
    [[nodiscard]] qint64 effectivePositionMs() const;
    [[nodiscard]] int lineIndexAt(qint64 effectivePositionMs) const;

    PlaybackClock& m_playbackClock;
    IOffsetProvider* m_offsetProvider = nullptr;
    QTimer m_timer;

    TrackInfo m_track;
    LyricsDocument m_document;
    int m_activeLineIndex = kNoLine;
    int m_leadTimeMs = kDefaultLeadTimeMs;
    qint64 m_toldAheadMs = kDefaultLeadTimeMs;
};

}  // namespace lw::core
