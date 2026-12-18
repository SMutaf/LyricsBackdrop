#include "lyrics/parallel_aggregator.h"

#include "core/enums.h"
#include "lyrics/lyrics_score.h"

#include <QLoggingCategory>
#include <QTimer>

#include <utility>

namespace lw::lyrics {
namespace {

Q_LOGGING_CATEGORY(logAggregator, "lw.lyrics.aggregator")

constexpr const char* kAggregatorId = "aggregator";

}  // namespace

// What one lookup is waiting for.
struct ParallelAggregator::Attempt {
    core::TrackInfo track;
    QTimer deadline;

    // How many sources have yet to answer, and how many of those that have
    // could not look at all.
    int outstanding = 0;
    int failures = 0;

    core::LyricsResult best;
    LyricsGrade bestGrade = LyricsGrade::None;
    int bestSourceIndex = -1;

    core::StatusEvent lastFailure;
};

ParallelAggregator::ParallelAggregator(QObject* parent) : core::ILyricsProvider(parent) {}

// Defined here rather than left implicit, because an Attempt is only a
// declaration in the header and a unique_ptr cannot destroy what it cannot
// see. Sources are observed, not owned: what is in flight at this point
// finishes into connections Qt has already severed.
ParallelAggregator::~ParallelAggregator() = default;

void ParallelAggregator::addSource(core::ILyricsProvider* source) {
    if (source == nullptr) {
        return;
    }

    const int index = static_cast<int>(m_sources.size());
    m_sources.append(source);

    connect(source,
            &core::ILyricsProvider::resultReady,
            this,
            [this, index](quint64 requestId, const core::LyricsResult& result) {
                onSourceResult(index, requestId, result);
            });
    connect(source,
            &core::ILyricsProvider::requestFailed,
            this,
            [this, index](quint64 requestId, const core::StatusEvent& status) {
                onSourceFailure(index, requestId, status);
            });
}

int ParallelAggregator::sourceCount() const {
    return static_cast<int>(m_sources.size());
}

void ParallelAggregator::setSourceEnabled(const QString& sourceId, bool enabled) {
    m_turnedOff.removeIf([&sourceId](const QString& each) {
        return each.compare(sourceId, Qt::CaseInsensitive) == 0;
    });
    if (!enabled) {
        m_turnedOff.append(sourceId);
    }
}

bool ParallelAggregator::isSourceEnabled(const QString& sourceId) const {
    return !m_turnedOff.contains(sourceId, Qt::CaseInsensitive);
}

void ParallelAggregator::setDeadlineMs(int deadlineMs) {
    m_deadlineMs = deadlineMs;
}

int ParallelAggregator::deadlineMs() const {
    return m_deadlineMs;
}

QString ParallelAggregator::id() const {
    return QString::fromUtf8(kAggregatorId);
}

void ParallelAggregator::request(quint64 requestId, const core::TrackInfo& track) {
    cancel(requestId);

    QList<core::ILyricsProvider*> asked;
    for (core::ILyricsProvider* source : std::as_const(m_sources)) {
        if (isSourceEnabled(source->id())) {
            asked.append(source);
        }
    }

    if (asked.isEmpty()) {
        // Every source turned off. Nothing looked, but nothing failed
        // either, so this is an answer rather than an outage.
        emit resultReady(requestId, core::LyricsResult::notFound(id()));
        return;
    }

    auto attempt = std::make_unique<Attempt>();
    attempt->track = track;
    attempt->outstanding = static_cast<int>(asked.size());
    attempt->best = core::LyricsResult::notFound(id());

    attempt->deadline.setSingleShot(true);
    attempt->deadline.setInterval(m_deadlineMs);
    connect(&attempt->deadline, &QTimer::timeout, this, [this, requestId] {
        qCDebug(logAggregator) << "deadline reached for request" << requestId;
        finish(requestId);
    });
    attempt->deadline.start();

    // Recorded before any source is asked: one that answers immediately
    // would otherwise find nothing to answer into.
    m_attempts.emplace(requestId, std::move(attempt));

    for (core::ILyricsProvider* source : std::as_const(asked)) {
        source->request(requestId, track);

        if (m_attempts.find(requestId) == m_attempts.end()) {
            // A source answered well enough to end the lookup before the
            // rest were even asked. Leaving them unasked is the point.
            break;
        }
    }
}

void ParallelAggregator::cancel(quint64 requestId) {
    const auto entry = m_attempts.find(requestId);
    if (entry == m_attempts.end()) {
        return;
    }

    entry->second->deadline.stop();

    // Erased first, so that a source answering from inside its own cancel
    // finds nothing waiting and stays quiet.
    m_attempts.erase(entry);
    cancelSources(requestId);
}

void ParallelAggregator::onSourceResult(int sourceIndex,
                                        quint64 requestId,
                                        const core::LyricsResult& result) {
    const auto entry = m_attempts.find(requestId);
    if (entry == m_attempts.end()) {
        return;  // already answered, or cancelled while in flight
    }

    Attempt& attempt = *entry->second;
    attempt.outstanding = qMax(0, attempt.outstanding - 1);

    const LyricsGrade grade = gradeOf(result);

    // Strictly better, or just as good from a source that was added earlier.
    // Ties go by that order rather than by arrival, so the same song does not
    // get different words depending on which source happened to be quicker.
    const bool nothingYet = attempt.bestSourceIndex < 0;
    const bool better =
        grade > attempt.bestGrade || (grade == attempt.bestGrade && grade != LyricsGrade::None &&
                                      (nothingYet || sourceIndex < attempt.bestSourceIndex));

    if (better) {
        attempt.best = result;
        attempt.bestGrade = grade;
        attempt.bestSourceIndex = sourceIndex;
    }

    if (attempt.bestGrade == kTopGrade || attempt.outstanding == 0) {
        finish(requestId);
    }
}

void ParallelAggregator::onSourceFailure(int sourceIndex,
                                         quint64 requestId,
                                         const core::StatusEvent& status) {
    const auto entry = m_attempts.find(requestId);
    if (entry == m_attempts.end()) {
        return;
    }

    Attempt& attempt = *entry->second;
    attempt.outstanding = qMax(0, attempt.outstanding - 1);
    ++attempt.failures;
    attempt.lastFailure = status;

    qCDebug(logAggregator) << "source" << sourceIndex << "could not look:" << status.detail;

    if (attempt.outstanding == 0) {
        finish(requestId);
    }
}

void ParallelAggregator::finish(quint64 requestId) {
    const auto entry = m_attempts.find(requestId);
    if (entry == m_attempts.end()) {
        return;
    }

    // Taken out of the map before anything is emitted, because whoever
    // receives the answer may start the next lookup and must not find this
    // one still here.
    const std::unique_ptr<Attempt> attempt = std::move(entry->second);
    m_attempts.erase(entry);

    attempt->deadline.stop();
    cancelSources(requestId);

    if (attempt->bestGrade != LyricsGrade::None) {
        qCDebug(logAggregator) << "request" << requestId << "answered by"
                               << attempt->best.providerId << "grade"
                               << static_cast<int>(attempt->bestGrade);
        emit resultReady(requestId, attempt->best);
        return;
    }

    // Nothing was found. Whether that means the song has no lyrics depends
    // on whether everybody managed to look: a source that failed, or one
    // still out at the deadline, might have been holding them.
    const bool everybodyLooked = attempt->failures == 0 && attempt->outstanding == 0;
    if (everybodyLooked) {
        emit resultReady(requestId, core::LyricsResult::notFound(id()));
        return;
    }

    core::StatusEvent status = attempt->lastFailure;
    if (attempt->failures == 0) {
        status.kind = core::StatusKind::NetworkUnavailable;
        status.detail =
            QStringLiteral("no source answered within %1 ms").arg(attempt->deadline.interval());
    }
    status.track = attempt->track;

    emit requestFailed(requestId, status);
}

void ParallelAggregator::cancelSources(quint64 requestId) {
    for (core::ILyricsProvider* source : m_sources) {
        source->cancel(requestId);
    }
}

}  // namespace lw::lyrics
