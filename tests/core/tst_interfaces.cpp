#include "core/enums.h"
#include "core/i_lyrics_provider.h"
#include "core/i_media_source.h"
#include "core/i_offset_provider.h"
#include "core/lyrics_document.h"
#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"

#include <QList>
#include <QMetaEnum>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QTest>
#include <QVariant>

using namespace lw::core;

namespace {

// Minimal stand-ins for the real implementations. They exist to prove that the
// interfaces can be implemented and that their signal signatures survive the
// meta-object system, which is what every later module depends on.

class StubMediaSource final : public IMediaSource {
    Q_OBJECT

public:
    void start() override {
        m_running = true;
    }

    void stop() override {
        m_running = false;
    }

    [[nodiscard]] bool isRunning() const {
        return m_running;
    }

    void publish(const TrackInfo& track,
                 PlaybackState state,
                 qint64 positionMs,
                 qint64 sampledAtMs) {
        emit trackChanged(track);
        emit playbackStateChanged(state);
        emit positionUpdated(positionMs, sampledAtMs);
    }

private:
    bool m_running = false;
};

class StubLyricsProvider final : public ILyricsProvider {
    Q_OBJECT

public:
    [[nodiscard]] QString id() const override {
        return QStringLiteral("stub");
    }

    void request(quint64 requestId, const TrackInfo& track) override {
        m_lastRequestId = requestId;
        m_lastTrack = track;
    }

    void cancel(quint64 requestId) override {
        m_cancelled.append(requestId);
    }

    [[nodiscard]] quint64 lastRequestId() const {
        return m_lastRequestId;
    }

    [[nodiscard]] const TrackInfo& lastTrack() const {
        return m_lastTrack;
    }

    [[nodiscard]] const QList<quint64>& cancelled() const {
        return m_cancelled;
    }

    void answer(quint64 requestId, const LyricsResult& result) {
        emit resultReady(requestId, result);
    }

    void fail(quint64 requestId, const StatusEvent& status) {
        emit requestFailed(requestId, status);
    }

private:
    quint64 m_lastRequestId = 0;
    TrackInfo m_lastTrack;
    QList<quint64> m_cancelled;
};

class StubOffsetProvider final : public IOffsetProvider {
    Q_OBJECT

public:
    [[nodiscard]] qint64 offsetMsFor(const TrackInfo& track) const override {
        return track.title == QStringLiteral("Second Song") ? -100 : m_offsetMs;
    }

    void setOffsetMs(qint64 offsetMs) {
        if (offsetMs == m_offsetMs) {
            return;
        }
        m_offsetMs = offsetMs;
        emit offsetChanged();
    }

private:
    qint64 m_offsetMs = 0;
};

TrackInfo makeTrack() {
    TrackInfo track;
    track.title = QStringLiteral("First Song");
    track.artist = QStringLiteral("First Artist");
    track.album = QStringLiteral("Placeholder Album");
    track.durationMs = 180000;
    track.sourceApp = QStringLiteral("Placeholder Player");
    return track;
}

}  // namespace

class TestInterfaces : public QObject {
    Q_OBJECT

private slots:
    void mediaSourceStartsAndStops();
    void mediaSourceSignalsCarryTheirArguments();
    void lyricsProviderRecordsRequestsAndCancellations();
    void lyricsProviderReportsResultsAndFailures();
    void offsetProviderAnswersPerTrack();
    void offsetProviderSignalsOnlyRealChanges();
    void enumValuesHaveNames();
};

void TestInterfaces::mediaSourceStartsAndStops() {
    StubMediaSource source;
    QVERIFY(!source.isRunning());

    source.start();
    QVERIFY(source.isRunning());

    source.stop();
    QVERIFY(!source.isRunning());
}

void TestInterfaces::mediaSourceSignalsCarryTheirArguments() {
    StubMediaSource source;

    QSignalSpy trackSpy(&source, &IMediaSource::trackChanged);
    QSignalSpy stateSpy(&source, &IMediaSource::playbackStateChanged);
    QSignalSpy positionSpy(&source, &IMediaSource::positionUpdated);
    QVERIFY(trackSpy.isValid());
    QVERIFY(stateSpy.isValid());
    QVERIFY(positionSpy.isValid());

    source.publish(makeTrack(), PlaybackState::Playing, 12500, 999000);

    QCOMPARE(trackSpy.count(), 1);
    const auto track = trackSpy.at(0).at(0).value<TrackInfo>();
    QCOMPARE(track.title, QStringLiteral("First Song"));
    QCOMPARE(track.durationMs, 180000);

    QCOMPARE(stateSpy.count(), 1);
    QCOMPARE(stateSpy.at(0).at(0).value<PlaybackState>(), PlaybackState::Playing);

    QCOMPARE(positionSpy.count(), 1);
    QCOMPARE(positionSpy.at(0).at(0).toLongLong(), 12500);
    QCOMPARE(positionSpy.at(0).at(1).toLongLong(), 999000);
}

void TestInterfaces::lyricsProviderRecordsRequestsAndCancellations() {
    StubLyricsProvider provider;
    QCOMPARE(provider.id(), QStringLiteral("stub"));

    provider.request(7, makeTrack());
    QCOMPARE(provider.lastRequestId(), 7U);
    QCOMPARE(provider.lastTrack().artist, QStringLiteral("First Artist"));

    provider.cancel(7);
    provider.cancel(8);
    QCOMPARE(provider.cancelled(), QList<quint64>({7, 8}));
}

void TestInterfaces::lyricsProviderReportsResultsAndFailures() {
    StubLyricsProvider provider;

    QSignalSpy resultSpy(&provider, &ILyricsProvider::resultReady);
    QSignalSpy failureSpy(&provider, &ILyricsProvider::requestFailed);
    QVERIFY(resultSpy.isValid());
    QVERIFY(failureSpy.isValid());

    LyricsResult result;
    result.document = LyricsDocument::synced(
        {{1000, QStringLiteral("First line")}, {2000, QStringLiteral("Second line")}});
    result.providerId = provider.id();
    result.durationMismatch = true;
    provider.answer(11, result);

    QCOMPARE(resultSpy.count(), 1);
    QCOMPARE(resultSpy.at(0).at(0).toULongLong(), 11U);
    const auto received = resultSpy.at(0).at(1).value<LyricsResult>();
    QVERIFY(received.found());
    QCOMPARE(received.kind(), LyricsKind::Synced);
    QCOMPARE(received.document.lines().size(), 2);
    QVERIFY(received.durationMismatch);

    provider.fail(12, StatusEvent{StatusKind::NetworkUnavailable, makeTrack(), {}});

    QCOMPARE(failureSpy.count(), 1);
    QCOMPARE(failureSpy.at(0).at(0).toULongLong(), 12U);
    const auto status = failureSpy.at(0).at(1).value<StatusEvent>();
    QCOMPARE(status.kind, StatusKind::NetworkUnavailable);
    QCOMPARE(status.track.title, QStringLiteral("First Song"));
}

void TestInterfaces::offsetProviderAnswersPerTrack() {
    StubOffsetProvider provider;
    QCOMPARE(provider.offsetMsFor(makeTrack()), 0);

    provider.setOffsetMs(300);
    QCOMPARE(provider.offsetMsFor(makeTrack()), 300);

    TrackInfo other = makeTrack();
    other.title = QStringLiteral("Second Song");
    QCOMPARE(provider.offsetMsFor(other), -100);
}

void TestInterfaces::offsetProviderSignalsOnlyRealChanges() {
    StubOffsetProvider provider;

    QSignalSpy spy(&provider, &IOffsetProvider::offsetChanged);
    QVERIFY(spy.isValid());

    provider.setOffsetMs(0);
    QCOMPARE(spy.count(), 0);

    provider.setOffsetMs(250);
    QCOMPARE(spy.count(), 1);

    provider.setOffsetMs(250);
    QCOMPARE(spy.count(), 1);

    provider.setOffsetMs(-250);
    QCOMPARE(spy.count(), 2);
}

void TestInterfaces::enumValuesHaveNames() {
    const QMetaEnum playback = QMetaEnum::fromType<PlaybackState>();
    QCOMPARE(playback.valueToKey(static_cast<int>(PlaybackState::Paused)), "Paused");

    const QMetaEnum lyrics = QMetaEnum::fromType<LyricsKind>();
    QCOMPARE(lyrics.valueToKey(static_cast<int>(LyricsKind::Synced)), "Synced");

    const QMetaEnum status = QMetaEnum::fromType<StatusKind>();
    QCOMPARE(status.valueToKey(static_cast<int>(StatusKind::PlainLyricsOnly)), "PlainLyricsOnly");
}

QTEST_GUILESS_MAIN(TestInterfaces)

#include "tst_interfaces.moc"
