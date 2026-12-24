#include "core/enums.h"
#include "core/i_lyrics_provider.h"
#include "core/lyrics_document.h"
#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"
#include "lyrics/parallel_aggregator.h"

#include <QObject>
#include <QSet>
#include <QSignalSpy>
#include <QString>
#include <QTest>

#include <memory>
#include <utility>

using lw::lyrics::ParallelAggregator;

namespace {

// A source the test answers for.
//
// Nothing here talks to a network: the point of the aggregator is what it
// does with answers and when, so the answers are handed to it directly and
// the timing is the test's to choose.
class FakeSource final : public lw::core::ILyricsProvider {
public:
    explicit FakeSource(QString sourceId) : m_id(std::move(sourceId)) {}

    [[nodiscard]] QString id() const override {
        return m_id;
    }

    void request(quint64 requestId, const lw::core::TrackInfo& track) override {
        ++m_requestCount;
        m_lastTrack = track;
        m_pending.insert(requestId);
    }

    void cancel(quint64 requestId) override {
        if (m_pending.remove(requestId)) {
            ++m_cancelCount;
        }
    }

    // What the test drives it with.
    void answerWith(quint64 requestId, const lw::core::LyricsResult& result) {
        m_pending.remove(requestId);
        emit resultReady(requestId, result);
    }

    void failWith(quint64 requestId, const QString& detail) {
        m_pending.remove(requestId);

        lw::core::StatusEvent status;
        status.kind = lw::core::StatusKind::NetworkUnavailable;
        status.detail = detail;
        emit requestFailed(requestId, status);
    }

    [[nodiscard]] int requestCount() const {
        return m_requestCount;
    }

    [[nodiscard]] int cancelCount() const {
        return m_cancelCount;
    }

    [[nodiscard]] bool wasAsked() const {
        return m_requestCount > 0;
    }

    [[nodiscard]] lw::core::TrackInfo lastTrack() const {
        return m_lastTrack;
    }

private:
    QString m_id;
    int m_requestCount = 0;
    int m_cancelCount = 0;
    QSet<quint64> m_pending;
    lw::core::TrackInfo m_lastTrack;
};

// Invented words throughout: a test must never carry real lyrics.
[[nodiscard]] lw::core::LyricsResult syncedFrom(const QString& sourceId, bool durationMismatch) {
    lw::core::LyricsResult result;
    result.document = lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First line")}, {2000, QStringLiteral("Second line")}});
    result.providerId = sourceId;
    result.durationMismatch = durationMismatch;
    return result;
}

[[nodiscard]] lw::core::LyricsResult plainFrom(const QString& sourceId) {
    lw::core::LyricsResult result;
    result.document = lw::core::LyricsDocument::plain(QStringLiteral("First line\nSecond line"));
    result.providerId = sourceId;
    return result;
}

[[nodiscard]] lw::core::TrackInfo aTrack() {
    lw::core::TrackInfo track;
    track.title = QStringLiteral("First Song");
    track.artist = QStringLiteral("First Artist");
    track.durationMs = 180000;
    return track;
}

constexpr quint64 kRequestId = 7;

}  // namespace

class TestParallelAggregator : public QObject {
    Q_OBJECT

private slots:
    void init();

    void asksEverySourceAtOnce();
    void passesTheTrackThroughUntouched();

    void endsAtOnceOnTimedWordsThatFit();
    void waitsForSomethingBetterThanPlainWords();
    void prefersTimingThatFitsOverTimingThatDoesNot();
    void settlesATieByTheOrderSourcesWereAdded();

    void answersWithTheBestSoFarAtTheDeadline();
    void reportsAFailureWhenNothingWasFoundAndSomeoneNeverAnswered();

    void keepsGoingWhenOneSourceFails();
    void reportsAFailureWhenEverySourceFails();
    void saysNoLyricsOnlyWhenEverySourceLookedAndFoundNothing();
    void doesNotCallItNoLyricsWhenOneSourceCouldNotLook();

    void cancellingStopsEverySource();
    void answersAtOnceWithNoSources();
    void leavesALoneSourceToItsOwnTimeout();

private:
    [[nodiscard]] lw::core::LyricsResult answer(const QSignalSpy& ready) const;

    std::unique_ptr<FakeSource> m_first;
    std::unique_ptr<FakeSource> m_second;
    std::unique_ptr<ParallelAggregator> m_aggregator;
};

void TestParallelAggregator::init() {
    m_first = std::make_unique<FakeSource>(QStringLiteral("first"));
    m_second = std::make_unique<FakeSource>(QStringLiteral("second"));

    m_aggregator = std::make_unique<ParallelAggregator>();

    // Short, so that the deadline can be reached without the test waiting
    // the three and a half seconds the application allows.
    m_aggregator->setDeadlineMs(300);
    m_aggregator->addSource(m_first.get());
    m_aggregator->addSource(m_second.get());
}

lw::core::LyricsResult TestParallelAggregator::answer(const QSignalSpy& ready) const {
    return ready.at(0).at(1).value<lw::core::LyricsResult>();
}

void TestParallelAggregator::asksEverySourceAtOnce() {
    m_aggregator->request(kRequestId, aTrack());

    // Together, not in turn: asking one and waiting makes the slowest
    // acceptable answer decide how long a lookup takes.
    QCOMPARE(m_first->requestCount(), 1);
    QCOMPARE(m_second->requestCount(), 1);
    QCOMPARE(m_aggregator->sourceCount(), 2);
}

void TestParallelAggregator::passesTheTrackThroughUntouched() {
    const lw::core::TrackInfo track = aTrack();
    m_aggregator->request(kRequestId, track);

    QCOMPARE(m_first->lastTrack(), track);
    QCOMPARE(m_second->lastTrack(), track);
}

void TestParallelAggregator::endsAtOnceOnTimedWordsThatFit() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    m_aggregator->request(kRequestId, aTrack());
    lw::core::LyricsResult timed = syncedFrom(QStringLiteral("first"), false);
    timed.document = lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First"), {{0, 400, QStringLiteral("First")}}}});
    m_first->answerWith(kRequestId, timed);

    // Nothing still in flight could beat this, so waiting for it would only
    // delay the words.
    QCOMPARE(ready.count(), 1);
    QCOMPARE(answer(ready).providerId, QStringLiteral("first"));
    QCOMPARE(m_second->cancelCount(), 1);
}

void TestParallelAggregator::waitsForSomethingBetterThanPlainWords() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    m_aggregator->request(kRequestId, aTrack());
    m_first->answerWith(kRequestId, plainFrom(QStringLiteral("first")));

    // Plain words are worth having but not worth stopping for.
    QCOMPARE(ready.count(), 0);

    m_second->answerWith(kRequestId, syncedFrom(QStringLiteral("second"), false));

    QCOMPARE(ready.count(), 1);
    QCOMPARE(answer(ready).providerId, QStringLiteral("second"));
    QCOMPARE(answer(ready).kind(), lw::core::LyricsKind::Synced);
}

void TestParallelAggregator::prefersTimingThatFitsOverTimingThatDoesNot() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    m_aggregator->request(kRequestId, aTrack());
    m_first->answerWith(kRequestId, syncedFrom(QStringLiteral("first"), true));
    QCOMPARE(ready.count(), 0);

    m_second->answerWith(kRequestId, syncedFrom(QStringLiteral("second"), false));

    QCOMPARE(ready.count(), 1);
    QCOMPARE(answer(ready).providerId, QStringLiteral("second"));
}

void TestParallelAggregator::settlesATieByTheOrderSourcesWereAdded() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    m_aggregator->request(kRequestId, aTrack());

    // The second source answers first, and the first one then matches it.
    // Which arrived sooner must not decide, or the same song would show
    // different words on different days.
    m_second->answerWith(kRequestId, plainFrom(QStringLiteral("second")));
    m_first->answerWith(kRequestId, plainFrom(QStringLiteral("first")));

    QCOMPARE(ready.count(), 1);
    QCOMPARE(answer(ready).providerId, QStringLiteral("first"));
}

void TestParallelAggregator::answersWithTheBestSoFarAtTheDeadline() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    m_aggregator->request(kRequestId, aTrack());
    m_first->answerWith(kRequestId, plainFrom(QStringLiteral("first")));

    // The second source never answers. Plain words now beat better words
    // that may never come.
    QTRY_COMPARE(ready.count(), 1);
    QCOMPARE(answer(ready).providerId, QStringLiteral("first"));
    QCOMPARE(m_second->cancelCount(), 1);
}

void TestParallelAggregator::reportsAFailureWhenNothingWasFoundAndSomeoneNeverAnswered() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_aggregator.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_aggregator->request(kRequestId, aTrack());
    m_first->answerWith(kRequestId, lw::core::LyricsResult::notFound(QStringLiteral("first")));

    // One source looked and found nothing; the other never answered. Calling
    // that "no lyrics exist" would have the cache write the song off for a
    // week on the word of a source that was merely slow.
    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(ready.count(), 0);

    const auto status = failed.at(0).at(1).value<lw::core::StatusEvent>();
    QCOMPARE(status.kind, lw::core::StatusKind::NetworkUnavailable);
    QVERIFY2(status.detail.contains(QStringLiteral("300")), qPrintable(status.detail));
}

void TestParallelAggregator::keepsGoingWhenOneSourceFails() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_aggregator.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_aggregator->request(kRequestId, aTrack());
    m_first->failWith(kRequestId, QStringLiteral("placeholder outage"));

    QCOMPARE(ready.count(), 0);
    QCOMPARE(failed.count(), 0);

    m_second->answerWith(kRequestId, syncedFrom(QStringLiteral("second"), false));

    // One source being down is exactly what having several is for.
    QCOMPARE(ready.count(), 1);
    QCOMPARE(failed.count(), 0);
    QCOMPARE(answer(ready).providerId, QStringLiteral("second"));
}

void TestParallelAggregator::reportsAFailureWhenEverySourceFails() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_aggregator.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_aggregator->request(kRequestId, aTrack());
    m_first->failWith(kRequestId, QStringLiteral("first outage"));
    m_second->failWith(kRequestId, QStringLiteral("second outage"));

    QCOMPARE(failed.count(), 1);
    QCOMPARE(ready.count(), 0);
    QCOMPARE(failed.at(0).at(1).value<lw::core::StatusEvent>().detail,
             QStringLiteral("second outage"));
}

void TestParallelAggregator::saysNoLyricsOnlyWhenEverySourceLookedAndFoundNothing() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_aggregator.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_aggregator->request(kRequestId, aTrack());
    m_first->answerWith(kRequestId, lw::core::LyricsResult::notFound(QStringLiteral("first")));
    m_second->answerWith(kRequestId, lw::core::LyricsResult::notFound(QStringLiteral("second")));

    // Everybody looked, nobody had it. That is an answer, and the one the
    // cache may record.
    QCOMPARE(ready.count(), 1);
    QCOMPARE(failed.count(), 0);
    QVERIFY(!answer(ready).found());
}

void TestParallelAggregator::doesNotCallItNoLyricsWhenOneSourceCouldNotLook() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_aggregator.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_aggregator->request(kRequestId, aTrack());
    m_first->answerWith(kRequestId, lw::core::LyricsResult::notFound(QStringLiteral("first")));
    m_second->failWith(kRequestId, QStringLiteral("placeholder outage"));

    // The source that was down might have been the one holding them.
    QCOMPARE(failed.count(), 1);
    QCOMPARE(ready.count(), 0);
}

void TestParallelAggregator::cancellingStopsEverySource() {
    QSignalSpy ready(m_aggregator.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_aggregator.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_aggregator->request(kRequestId, aTrack());
    m_aggregator->cancel(kRequestId);

    QCOMPARE(m_first->cancelCount(), 1);
    QCOMPARE(m_second->cancelCount(), 1);

    // An answer that arrives anyway belongs to a track that is no longer
    // playing, and saying nothing is the whole point of cancelling.
    m_first->answerWith(kRequestId, syncedFrom(QStringLiteral("first"), false));
    QTest::qWait(500);

    QCOMPARE(ready.count(), 0);
    QCOMPARE(failed.count(), 0);
}

void TestParallelAggregator::answersAtOnceWithNoSources() {
    ParallelAggregator empty;

    QSignalSpy ready(&empty, &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(&empty, &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    empty.request(kRequestId, aTrack());

    // Nothing looked, but nothing is broken either.
    QCOMPARE(ready.count(), 1);
    QCOMPARE(failed.count(), 0);
    QVERIFY(!ready.at(0).at(1).value<lw::core::LyricsResult>().found());
}

void TestParallelAggregator::leavesALoneSourceToItsOwnTimeout() {
    FakeSource only(QStringLiteral("only"));
    ParallelAggregator alone;
    alone.setDeadlineMs(50);
    alone.addSource(&only);

    QSignalSpy ready(&alone, &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(&alone, &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    // Well past the deadline, which is there to keep one slow source from
    // holding back another: here there is no other, and the source asks again
    // by itself when its first try comes to nothing.
    alone.request(kRequestId, aTrack());
    QTest::qWait(200);
    QCOMPARE(failed.count(), 0);
    QCOMPARE(ready.count(), 0);

    only.answerWith(kRequestId, lw::core::LyricsResult::notFound(QStringLiteral("only")));
    QCOMPARE(ready.count(), 1);
    QCOMPARE(failed.count(), 0);
}

QTEST_GUILESS_MAIN(TestParallelAggregator)

#include "tst_parallel_aggregator.moc"
