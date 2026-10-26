#include "core/track_debouncer.h"
#include "core/track_info.h"

#include <QObject>
#include <QSignalSpy>
#include <QTest>

using namespace lw::core;

namespace {

// Short enough to keep the suite fast, long enough that several submits fit
// inside one window without racing the timer.
constexpr int kTestDelayMs = 60;

TrackInfo makeTrack(const QString& title, const QString& artist = {}, qint64 durationMs = 0) {
    TrackInfo track;
    track.title = title;
    track.artist = artist;
    track.durationMs = durationMs;
    track.sourceApp = QStringLiteral("Placeholder Player");
    return track;
}

}  // namespace

class TestTrackDebouncer : public QObject {
    Q_OBJECT

private slots:
    void init();

    void defaultsToTheDelayFromTheBrief();
    void publishesAfterTheDelay();
    void collapsesABurstIntoOneChange();
    void ignoresRepeatsOfTheSettledTrack();
    void cancelsWhenMetadataFlickersBack();
    void publishesTheEmptyTrackWhenPlaybackEnds();
    void flushPublishesImmediately();
    void flushWithoutPendingTrackDoesNothing();
    void resetForgetsWhatWasPublished();
    void changingTheDelayRestartsAPendingWait();

private:
    TrackDebouncer m_debouncer;
};

void TestTrackDebouncer::init() {
    m_debouncer.reset();
    m_debouncer.setDelayMs(kTestDelayMs);
}

void TestTrackDebouncer::defaultsToTheDelayFromTheBrief() {
    const TrackDebouncer fresh;
    QCOMPARE(fresh.delayMs(), TrackDebouncer::kDefaultDelayMs);
    QCOMPARE(TrackDebouncer::kDefaultDelayMs, 300);
    QVERIFY(!fresh.hasPendingTrack());
    QVERIFY(fresh.settledTrack().isEmpty());
}

void TestTrackDebouncer::publishesAfterTheDelay() {
    QSignalSpy spy(&m_debouncer, &TrackDebouncer::trackSettled);
    QVERIFY(spy.isValid());

    m_debouncer.submit(makeTrack(QStringLiteral("First Song"), QStringLiteral("First Artist")));
    QVERIFY(m_debouncer.hasPendingTrack());
    QCOMPARE(spy.count(), 0);

    QVERIFY(spy.wait(kTestDelayMs * 10));
    QCOMPARE(spy.count(), 1);
    QVERIFY(!m_debouncer.hasPendingTrack());

    const auto settled = spy.at(0).at(0).value<TrackInfo>();
    QCOMPARE(settled.title, QStringLiteral("First Song"));
    QCOMPARE(settled.artist, QStringLiteral("First Artist"));
    QCOMPARE(m_debouncer.settledTrack(), settled);
}

void TestTrackDebouncer::collapsesABurstIntoOneChange() {
    QSignalSpy spy(&m_debouncer, &TrackDebouncer::trackSettled);

    // The shape of a real update burst: title first, then the artist, then a
    // corrected duration.
    m_debouncer.submit(makeTrack(QStringLiteral("First Song")));
    m_debouncer.submit(makeTrack(QStringLiteral("First Song"), QStringLiteral("First Artist")));
    m_debouncer.submit(
        makeTrack(QStringLiteral("First Song"), QStringLiteral("First Artist"), 185000));

    QVERIFY(spy.wait(kTestDelayMs * 10));
    QCOMPARE(spy.count(), 1);

    const auto settled = spy.at(0).at(0).value<TrackInfo>();
    QCOMPARE(settled.durationMs, 185000);
}

void TestTrackDebouncer::ignoresRepeatsOfTheSettledTrack() {
    QSignalSpy spy(&m_debouncer, &TrackDebouncer::trackSettled);

    const TrackInfo track = makeTrack(QStringLiteral("First Song"), QStringLiteral("First Artist"));
    m_debouncer.submit(track);
    QVERIFY(spy.wait(kTestDelayMs * 10));
    QCOMPARE(spy.count(), 1);

    m_debouncer.submit(track);
    m_debouncer.submit(track);
    QVERIFY(!m_debouncer.hasPendingTrack());
    QVERIFY(!spy.wait(kTestDelayMs * 4));
    QCOMPARE(spy.count(), 1);
}

void TestTrackDebouncer::cancelsWhenMetadataFlickersBack() {
    QSignalSpy spy(&m_debouncer, &TrackDebouncer::trackSettled);

    const TrackInfo track = makeTrack(QStringLiteral("First Song"), QStringLiteral("First Artist"));
    m_debouncer.submit(track);
    QVERIFY(spy.wait(kTestDelayMs * 10));
    QCOMPARE(spy.count(), 1);

    // A momentary gap in the metadata that is filled again before the delay
    // elapses must not be reported at all.
    m_debouncer.submit(TrackInfo{});
    QVERIFY(m_debouncer.hasPendingTrack());
    m_debouncer.submit(track);
    QVERIFY(!m_debouncer.hasPendingTrack());

    QVERIFY(!spy.wait(kTestDelayMs * 4));
    QCOMPARE(spy.count(), 1);
}

void TestTrackDebouncer::publishesTheEmptyTrackWhenPlaybackEnds() {
    QSignalSpy spy(&m_debouncer, &TrackDebouncer::trackSettled);

    m_debouncer.submit(makeTrack(QStringLiteral("First Song")));
    QVERIFY(spy.wait(kTestDelayMs * 10));

    // The session going away is a real change and has to reach the view.
    m_debouncer.submit(TrackInfo{});
    QVERIFY(spy.wait(kTestDelayMs * 10));
    QCOMPARE(spy.count(), 2);
    QVERIFY(spy.at(1).at(0).value<TrackInfo>().isEmpty());
}

void TestTrackDebouncer::flushPublishesImmediately() {
    QSignalSpy spy(&m_debouncer, &TrackDebouncer::trackSettled);

    m_debouncer.setDelayMs(60000);
    m_debouncer.submit(makeTrack(QStringLiteral("First Song")));
    QCOMPARE(spy.count(), 0);

    m_debouncer.flush();
    QCOMPARE(spy.count(), 1);
    QVERIFY(!m_debouncer.hasPendingTrack());

    // The pending wait is gone, so nothing fires a second time.
    QVERIFY(!spy.wait(kTestDelayMs * 4));
    QCOMPARE(spy.count(), 1);
}

void TestTrackDebouncer::flushWithoutPendingTrackDoesNothing() {
    QSignalSpy spy(&m_debouncer, &TrackDebouncer::trackSettled);

    m_debouncer.flush();
    QCOMPARE(spy.count(), 0);
}

void TestTrackDebouncer::resetForgetsWhatWasPublished() {
    QSignalSpy spy(&m_debouncer, &TrackDebouncer::trackSettled);

    const TrackInfo track = makeTrack(QStringLiteral("First Song"));
    m_debouncer.submit(track);
    QVERIFY(spy.wait(kTestDelayMs * 10));
    QCOMPARE(spy.count(), 1);

    m_debouncer.reset();
    QVERIFY(m_debouncer.settledTrack().isEmpty());
    QVERIFY(!m_debouncer.hasPendingTrack());

    // After a reset the same track counts as new again.
    m_debouncer.setDelayMs(kTestDelayMs);
    m_debouncer.submit(track);
    QVERIFY(spy.wait(kTestDelayMs * 10));
    QCOMPARE(spy.count(), 2);
}

void TestTrackDebouncer::changingTheDelayRestartsAPendingWait() {
    QSignalSpy spy(&m_debouncer, &TrackDebouncer::trackSettled);

    m_debouncer.setDelayMs(60000);
    m_debouncer.submit(makeTrack(QStringLiteral("First Song")));
    QCOMPARE(spy.count(), 0);

    m_debouncer.setDelayMs(0);
    QVERIFY(spy.wait(kTestDelayMs * 10));
    QCOMPARE(spy.count(), 1);
}

QTEST_GUILESS_MAIN(TestTrackDebouncer)

#include "tst_track_debouncer.moc"
