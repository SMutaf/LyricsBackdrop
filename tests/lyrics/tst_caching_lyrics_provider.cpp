#include "core/enums.h"
#include "core/i_lyrics_provider.h"
#include "core/lyrics_document.h"
#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"
#include "lyrics/caching_lyrics_provider.h"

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

// A source whose answers the test decides, so the cache can be driven through
// every outcome without a network.
class StubProvider final : public core::ILyricsProvider {
    Q_OBJECT

public:
    enum class Behaviour {
        Find,
        FindNothing,
        Fail,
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
        }
    }

    void cancel(quint64 requestId) override {
        Q_UNUSED(requestId)
    }

    [[nodiscard]] int requestCount() const {
        return m_requestCount;
    }

private:
    QString m_name;
    Behaviour m_behaviour;
    int m_requestCount = 0;
};

}  // namespace

class TestCachingLyricsProvider : public QObject {
    Q_OBJECT

private slots:
    void answersWithoutAskingTheSourceBehindIt();
    void remembersThatNothingWasFound();
    void doesNotRememberAFailure();
    void honoursAnOverride();
};

void TestCachingLyricsProvider::answersWithoutAskingTheSourceBehindIt() {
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

void TestCachingLyricsProvider::remembersThatNothingWasFound() {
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

void TestCachingLyricsProvider::doesNotRememberAFailure() {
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

void TestCachingLyricsProvider::honoursAnOverride() {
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

QTEST_GUILESS_MAIN(TestCachingLyricsProvider)

#include "tst_caching_lyrics_provider.moc"
