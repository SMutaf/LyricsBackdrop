#include "core/enums.h"
#include "core/i_lyrics_provider.h"
#include "core/lyrics_document.h"
#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"
#include "lyrics/caching_lyrics_provider.h"
#include "lyrics/provider_chain.h"

#include <QList>
#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace lw;

namespace {

core::TrackInfo makeTrack(const QString& title = QStringLiteral("First Song")) {
    core::TrackInfo track;
    track.title = title;
    track.artist = QStringLiteral("First Artist");
    track.durationMs = 180000;
    return track;
}

core::LyricsResult foundResult(const QString& providerId) {
    core::LyricsResult result;
    result.document = core::LyricsDocument::synced({{1000, QStringLiteral("First line")}});
    result.providerId = providerId;
    return result;
}

// A source whose answers the test decides, so the chain can be driven through
// every outcome without a network.
class StubProvider final : public core::ILyricsProvider {
    Q_OBJECT

public:
    enum class Behaviour {
        Find,
        FindNothing,
        Fail,
        StaySilent,
    };

    explicit StubProvider(QString name, Behaviour behaviour = Behaviour::FindNothing)
        : m_name(std::move(name)), m_behaviour(behaviour) {}

    [[nodiscard]] QString id() const override {
        return m_name;
    }

    void setBehaviour(Behaviour behaviour) {
        m_behaviour = behaviour;
    }

    void request(quint64 requestId, const core::TrackInfo& track) override {
        ++m_requestCount;
        m_lastTrack = track;

        switch (m_behaviour) {
        case Behaviour::Find:
            emit resultReady(requestId, foundResult(m_name));
            break;
        case Behaviour::FindNothing:
            emit resultReady(requestId, core::LyricsResult::notFound(m_name));
            break;
        case Behaviour::Fail: {
            core::StatusEvent status;
            status.kind = core::StatusKind::NetworkUnavailable;
            status.track = track;
            status.detail = m_name;
            emit requestFailed(requestId, status);
            break;
        }
        case Behaviour::StaySilent:
            m_silentRequests.append(requestId);
            break;
        }
    }

    void cancel(quint64 requestId) override {
        m_cancelled.append(requestId);
        m_silentRequests.removeAll(requestId);
    }

    // Answers a request that was held back, the way a slow network would.
    void answerLate(quint64 requestId, bool found) {
        emit resultReady(requestId,
                         found ? foundResult(m_name) : core::LyricsResult::notFound(m_name));
    }

    [[nodiscard]] int requestCount() const {
        return m_requestCount;
    }

    [[nodiscard]] const QList<quint64>& cancelled() const {
        return m_cancelled;
    }

    [[nodiscard]] const core::TrackInfo& lastTrack() const {
        return m_lastTrack;
    }

private:
    QString m_name;
    Behaviour m_behaviour;
    int m_requestCount = 0;
    QList<quint64> m_cancelled;
    QList<quint64> m_silentRequests;
    core::TrackInfo m_lastTrack;
};

}  // namespace

class TestProviderChain : public QObject {
    Q_OBJECT

private slots:
    void anEmptyChainFindsNothing();
    void theFirstSourceThatFindsSomethingWins();
    void asksTheNextSourceWhenOneFindsNothing();
    void doesNotAskLaterSourcesOnceSomethingIsFound();
    void passesTheTrackThroughUntouched();
    void reportsAFailureWhenNobodyCouldLook();
    void prefersAFindOverAnEarlierFailure();
    void cancellingStopsTheSourceInProgress();
    void ignoresALateAnswerFromASourceAlreadyPassed();
    void ignoresDuplicateAndNullProviders();

    void cacheAnswersWithoutAskingTheSourceBehindIt();
    void cacheRemembersThatNothingWasFound();
    void cacheDoesNotRememberAFailure();
    void cacheHonoursAnOverride();
};

void TestProviderChain::anEmptyChainFindsNothing() {
    lyrics::ProviderChain chain;
    QSignalSpy resultSpy(&chain, &core::ILyricsProvider::resultReady);

    chain.request(1, makeTrack());

    QCOMPARE(resultSpy.count(), 1);
    QVERIFY(!resultSpy.at(0).at(1).value<core::LyricsResult>().found());
}

void TestProviderChain::theFirstSourceThatFindsSomethingWins() {
    StubProvider first(QStringLiteral("first"), StubProvider::Behaviour::Find);
    StubProvider second(QStringLiteral("second"), StubProvider::Behaviour::Find);

    lyrics::ProviderChain chain;
    chain.addProvider(&first);
    chain.addProvider(&second);
    QCOMPARE(chain.providerCount(), 2);

    QSignalSpy resultSpy(&chain, &core::ILyricsProvider::resultReady);
    chain.request(7, makeTrack());

    QCOMPARE(resultSpy.count(), 1);
    QCOMPARE(resultSpy.at(0).at(0).toULongLong(), 7U);
    QCOMPARE(resultSpy.at(0).at(1).value<core::LyricsResult>().providerId, QStringLiteral("first"));
    QCOMPARE(second.requestCount(), 0);
}

void TestProviderChain::asksTheNextSourceWhenOneFindsNothing() {
    StubProvider first(QStringLiteral("first"), StubProvider::Behaviour::FindNothing);
    StubProvider second(QStringLiteral("second"), StubProvider::Behaviour::Find);

    lyrics::ProviderChain chain;
    chain.addProvider(&first);
    chain.addProvider(&second);

    QSignalSpy resultSpy(&chain, &core::ILyricsProvider::resultReady);
    chain.request(1, makeTrack());

    QCOMPARE(first.requestCount(), 1);
    QCOMPARE(second.requestCount(), 1);
    QCOMPARE(resultSpy.count(), 1);
    QCOMPARE(resultSpy.at(0).at(1).value<core::LyricsResult>().providerId,
             QStringLiteral("second"));
}

void TestProviderChain::doesNotAskLaterSourcesOnceSomethingIsFound() {
    StubProvider first(QStringLiteral("first"), StubProvider::Behaviour::Find);
    StubProvider second(QStringLiteral("second"), StubProvider::Behaviour::Find);
    StubProvider third(QStringLiteral("third"), StubProvider::Behaviour::Find);

    lyrics::ProviderChain chain;
    chain.addProvider(&first);
    chain.addProvider(&second);
    chain.addProvider(&third);

    chain.request(1, makeTrack());

    QCOMPARE(first.requestCount(), 1);
    QCOMPARE(second.requestCount(), 0);
    QCOMPARE(third.requestCount(), 0);
}

void TestProviderChain::passesTheTrackThroughUntouched() {
    StubProvider first(QStringLiteral("first"), StubProvider::Behaviour::Find);

    lyrics::ProviderChain chain;
    chain.addProvider(&first);

    const core::TrackInfo track = makeTrack(QStringLiteral("First Song (Official Video)"));
    chain.request(1, track);

    // Each source decides for itself how to turn a track into a query, so the
    // chain must not clean anything up on the way.
    QCOMPARE(first.lastTrack(), track);
}

void TestProviderChain::reportsAFailureWhenNobodyCouldLook() {
    StubProvider first(QStringLiteral("first"), StubProvider::Behaviour::Fail);
    StubProvider second(QStringLiteral("second"), StubProvider::Behaviour::FindNothing);

    lyrics::ProviderChain chain;
    chain.addProvider(&first);
    chain.addProvider(&second);

    QSignalSpy resultSpy(&chain, &core::ILyricsProvider::resultReady);
    QSignalSpy failureSpy(&chain, &core::ILyricsProvider::requestFailed);

    chain.request(1, makeTrack());

    // A source that could not look at all must not turn into "this song has
    // no lyrics", which would then be remembered for a week.
    QCOMPARE(resultSpy.count(), 0);
    QCOMPARE(failureSpy.count(), 1);
    QCOMPARE(failureSpy.at(0).at(1).value<core::StatusEvent>().kind,
             core::StatusKind::NetworkUnavailable);
}

void TestProviderChain::prefersAFindOverAnEarlierFailure() {
    StubProvider first(QStringLiteral("first"), StubProvider::Behaviour::Fail);
    StubProvider second(QStringLiteral("second"), StubProvider::Behaviour::Find);

    lyrics::ProviderChain chain;
    chain.addProvider(&first);
    chain.addProvider(&second);

    QSignalSpy resultSpy(&chain, &core::ILyricsProvider::resultReady);
    QSignalSpy failureSpy(&chain, &core::ILyricsProvider::requestFailed);

    chain.request(1, makeTrack());

    QCOMPARE(failureSpy.count(), 0);
    QCOMPARE(resultSpy.count(), 1);
    QVERIFY(resultSpy.at(0).at(1).value<core::LyricsResult>().found());
}

void TestProviderChain::cancellingStopsTheSourceInProgress() {
    StubProvider first(QStringLiteral("first"), StubProvider::Behaviour::StaySilent);

    lyrics::ProviderChain chain;
    chain.addProvider(&first);

    QSignalSpy resultSpy(&chain, &core::ILyricsProvider::resultReady);
    chain.request(42, makeTrack());
    chain.cancel(42);

    QCOMPARE(first.cancelled(), QList<quint64>({42}));
    QCOMPARE(resultSpy.count(), 0);
}

void TestProviderChain::ignoresALateAnswerFromASourceAlreadyPassed() {
    StubProvider first(QStringLiteral("first"), StubProvider::Behaviour::StaySilent);
    StubProvider second(QStringLiteral("second"), StubProvider::Behaviour::StaySilent);

    lyrics::ProviderChain chain;
    chain.addProvider(&first);
    chain.addProvider(&second);

    QSignalSpy resultSpy(&chain, &core::ILyricsProvider::resultReady);
    chain.request(5, makeTrack());

    // The first source says it found nothing, so the chain moves on, and then
    // the first source answers again.
    first.answerLate(5, false);
    QCOMPARE(second.requestCount(), 1);

    first.answerLate(5, true);
    QCOMPARE(resultSpy.count(), 0);

    second.answerLate(5, true);
    QCOMPARE(resultSpy.count(), 1);
    QCOMPARE(resultSpy.at(0).at(1).value<core::LyricsResult>().providerId,
             QStringLiteral("second"));
}

void TestProviderChain::ignoresDuplicateAndNullProviders() {
    StubProvider first(QStringLiteral("first"), StubProvider::Behaviour::Find);

    lyrics::ProviderChain chain;
    chain.addProvider(nullptr);
    chain.addProvider(&first);
    chain.addProvider(&first);

    QCOMPARE(chain.providerCount(), 1);
}

void TestProviderChain::cacheAnswersWithoutAskingTheSourceBehindIt() {
    StubProvider source(QStringLiteral("source"), StubProvider::Behaviour::Find);
    lyrics::CachingLyricsProvider cached(source, QStringLiteral(":memory:"));

    QSignalSpy resultSpy(&cached, &core::ILyricsProvider::resultReady);
    QSignalSpy lookupSpy(&cached, &lyrics::CachingLyricsProvider::lookupFinished);

    cached.request(1, makeTrack());
    QVERIFY(resultSpy.wait(5000));
    QCOMPARE(source.requestCount(), 1);
    QCOMPARE(lookupSpy.at(0).at(1).toBool(), false);

    cached.request(2, makeTrack());
    QTRY_COMPARE(resultSpy.count(), 2);

    // The second lookup is answered from the cache, so the source behind it
    // is never contacted.
    QCOMPARE(source.requestCount(), 1);
    QCOMPARE(lookupSpy.at(1).at(1).toBool(), true);
    QVERIFY(resultSpy.at(1).at(1).value<core::LyricsResult>().found());
}

void TestProviderChain::cacheRemembersThatNothingWasFound() {
    StubProvider source(QStringLiteral("source"), StubProvider::Behaviour::FindNothing);
    lyrics::CachingLyricsProvider cached(source, QStringLiteral(":memory:"));

    QSignalSpy resultSpy(&cached, &core::ILyricsProvider::resultReady);

    cached.request(1, makeTrack());
    QTRY_COMPARE(resultSpy.count(), 1);
    QCOMPARE(source.requestCount(), 1);

    cached.request(2, makeTrack());
    QTRY_COMPARE(resultSpy.count(), 2);

    // Having looked and found nothing is worth remembering: it is what keeps
    // the same fruitless search from running on every play.
    QCOMPARE(source.requestCount(), 1);
    QVERIFY(!resultSpy.at(1).at(1).value<core::LyricsResult>().found());
}

void TestProviderChain::cacheDoesNotRememberAFailure() {
    StubProvider source(QStringLiteral("source"), StubProvider::Behaviour::Fail);
    lyrics::CachingLyricsProvider cached(source, QStringLiteral(":memory:"));

    QSignalSpy failureSpy(&cached, &core::ILyricsProvider::requestFailed);

    cached.request(1, makeTrack());
    QTRY_COMPARE(failureSpy.count(), 1);

    source.setBehaviour(StubProvider::Behaviour::Find);
    QSignalSpy resultSpy(&cached, &core::ILyricsProvider::resultReady);
    cached.request(2, makeTrack());
    QTRY_COMPARE(resultSpy.count(), 1);

    // A momentary outage must not hide the lyrics for a week, so the source
    // is asked again and this time it answers.
    QCOMPARE(source.requestCount(), 2);
    QVERIFY(resultSpy.at(0).at(1).value<core::LyricsResult>().found());
}

void TestProviderChain::cacheHonoursAnOverride() {
    StubProvider source(QStringLiteral("source"), StubProvider::Behaviour::Find);
    lyrics::CachingLyricsProvider cached(source, QStringLiteral(":memory:"));

    cached.storeOverride(makeTrack(), foundResult(QStringLiteral("manual")));

    QSignalSpy resultSpy(&cached, &core::ILyricsProvider::resultReady);
    cached.request(1, makeTrack());
    QTRY_COMPARE(resultSpy.count(), 1);

    QCOMPARE(source.requestCount(), 0);
    QCOMPARE(resultSpy.at(0).at(1).value<core::LyricsResult>().providerId,
             QStringLiteral("manual"));
}

QTEST_GUILESS_MAIN(TestProviderChain)

#include "tst_provider_chain.moc"
