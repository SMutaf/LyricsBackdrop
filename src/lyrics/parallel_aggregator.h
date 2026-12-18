#pragma once

#include "core/i_lyrics_provider.h"
#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"

#include <QList>
#include <QStringList>
#include <QObject>
#include <QString>
#include <QtGlobal>

#include <map>
#include <memory>

namespace lw::lyrics {

// Asks every source at once and answers with the best of what comes back.
//
// Sources disagree about which songs they hold and about whether they have
// timings for them, and the one that answers first is not the one with the
// best answer. Asking them in turn makes the slowest acceptable answer decide
// how long a lookup takes and lets a merely quick source win; asking them
// together costs a handful of requests per song and lets the answer be chosen
// on merit.
//
// A lookup ends the moment a source returns timed words whose length fits the
// track, because nothing still in flight could beat that. Otherwise it runs
// until every source has answered or the deadline passes, whichever comes
// first, and the best answer so far is used.
//
// Nothing found is only reported as "no lyrics" when every source managed to
// look and none of them had any. If one failed, or one never answered in
// time, the lookup reports a failure instead: the cache records what it is
// told, and writing a song off for a week because a source was briefly down
// is how lyrics that exist stop appearing.
class ParallelAggregator final : public core::ILyricsProvider {
    Q_OBJECT

public:
    // Long enough for a slow source to answer, short enough that a song is
    // not half over before its words appear.
    static constexpr int kDefaultDeadlineMs = 3500;

    explicit ParallelAggregator(QObject* parent = nullptr);
    ~ParallelAggregator() override;

    // Sources are observed, not owned, and must outlive this object. The
    // order they are added in settles ties, so that two sources answering
    // equally well give the same result every time rather than whichever was
    // quicker.
    void addSource(core::ILyricsProvider* source);
    [[nodiscard]] int sourceCount() const;

    // A source can be turned off and on again while the program runs: one
    // that is off is not asked, and the lookups already under way finish
    // as they started. Matched by the source's id.
    void setSourceEnabled(const QString& sourceId, bool enabled);
    [[nodiscard]] bool isSourceEnabled(const QString& sourceId) const;

    // Replaceable so the deadline can be tested without waiting for it.
    void setDeadlineMs(int deadlineMs);
    [[nodiscard]] int deadlineMs() const;

    [[nodiscard]] QString id() const override;

    void request(quint64 requestId, const core::TrackInfo& track) override;
    void cancel(quint64 requestId) override;

private:
    struct Attempt;

    void onSourceResult(int sourceIndex, quint64 requestId, const core::LyricsResult& result);
    void onSourceFailure(int sourceIndex, quint64 requestId, const core::StatusEvent& status);
    void finish(quint64 requestId);
    void cancelSources(quint64 requestId);

    QList<core::ILyricsProvider*> m_sources;
    QStringList m_turnedOff;

    // Move-only values, so not a QHash: every mutating call on a Qt container
    // may detach, and detaching copies.
    std::map<quint64, std::unique_ptr<Attempt>> m_attempts;

    int m_deadlineMs = kDefaultDeadlineMs;
};

}  // namespace lw::lyrics
