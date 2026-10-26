#include "classifier/content_class.h"
#include "core/enums.h"
#include "core/status_event.h"
#include "core/track_info.h"
#include "notifications/i_status_sink.h"
#include "notifications/notice.h"
#include "notifications/notification_service.h"

#include <QList>
#include <QObject>
#include <QSignalSpy>
#include <QStringList>
#include <QTest>

#include <memory>

using namespace lw;
using classifier::ContentClass;
using notifications::Notice;
using notifications::NoticeChannel;

namespace {

core::TrackInfo makeTrack(const QString& title = QStringLiteral("First Song"),
                          const QString& artist = QStringLiteral("First Artist")) {
    core::TrackInfo track;
    track.title = title;
    track.artist = artist;
    track.durationMs = 180000;
    return track;
}

core::StatusEvent makeStatus(core::StatusKind kind, const core::TrackInfo& track = makeTrack()) {
    core::StatusEvent status;
    status.kind = kind;
    status.track = track;
    return status;
}

// A sink that only records what it was handed, so the routing can be read off
// directly.
class RecordingSink final : public notifications::IStatusSink {
    Q_OBJECT

public:
    explicit RecordingSink(NoticeChannel channel) : m_channel(channel) {}

    [[nodiscard]] NoticeChannel channel() const override {
        return m_channel;
    }

    void present(const Notice& notice) override {
        m_notices.append(notice);
    }

    void trackChanged(const core::TrackInfo& track) override {
        m_tracks.append(track);
    }

    [[nodiscard]] const QList<Notice>& notices() const {
        return m_notices;
    }

    [[nodiscard]] const QList<core::TrackInfo>& tracks() const {
        return m_tracks;
    }

    [[nodiscard]] int count() const {
        return static_cast<int>(m_notices.size());
    }

    // Pretends the user picked an action the notice offered.
    void chooseManualSearch(const core::TrackInfo& track) {
        emit manualSearchRequested(track);
    }

    void chooseMuteArtist(const QString& artist) {
        emit muteArtistRequested(artist);
    }

private:
    NoticeChannel m_channel;
    QList<Notice> m_notices;
    QList<core::TrackInfo> m_tracks;
};

}  // namespace

class TestNotificationService : public QObject {
    Q_OBJECT

private slots:
    void init();

    void ignoresNullAndDuplicateSinks();
    void tellsANewSinkWhatIsPlaying();

    void sendsEveryStatusToTheTooltipAndTheWallpaper();
    void saysEachStatusOnlyOncePerTrack();
    void saysItAgainForANewTrack();

    void alertsOnlyAboutMissingLyrics();
    void alertsOnlyWhenTheTrackIsMusic_data();
    void alertsOnlyWhenTheTrackIsMusic();
    void doesNotAlertBeforeTheTrackIsClassified();
    void releasesAHeldAlertOnceTheVerdictArrives();
    void dropsAHeldAlertWhenTheVerdictIsNotMusic();
    void dropsAHeldAlertWhenTheTrackChanges();
    void alertsAtMostOncePerTrack();
    void doesNotAlertTwiceAfterHolding();

    void respectsTheNotificationSetting();
    void switchingAlertsBackOnDoesNotReplayWhatWasMissed();
    void respectsMutedArtists();
    void mutingIsCaseAndSpacingInsensitive();
    void mutingAnArtistDropsAHeldAlert();
    void unmutingLetsAlertsThroughAgain();

    void forwardsManualSearchFromASink();
    void mutesTheArtistWhenASinkReportsIt();
    void survivesASinkBeingDestroyed();

private:
    std::unique_ptr<notifications::NotificationService> m_service;
};

void TestNotificationService::init() {
    // Each test gets a service with no history, no sinks and default settings.
    m_service = std::make_unique<notifications::NotificationService>();
}

void TestNotificationService::ignoresNullAndDuplicateSinks() {
    RecordingSink tray(NoticeChannel::Tray);

    m_service->addSink(nullptr);
    QCOMPARE(m_service->sinkCount(), 0);

    m_service->addSink(&tray);
    m_service->addSink(&tray);
    QCOMPARE(m_service->sinkCount(), 1);

    m_service->removeSink(&tray);
    QCOMPARE(m_service->sinkCount(), 0);
}

void TestNotificationService::tellsANewSinkWhatIsPlaying() {
    m_service->setCurrentTrack(makeTrack());

    RecordingSink tray(NoticeChannel::Tray);
    m_service->addSink(&tray);

    // A sink added part way through a track still needs to know what is on.
    QCOMPARE(tray.tracks().size(), 1);
    QCOMPARE(tray.tracks().at(0).title, QStringLiteral("First Song"));
}

void TestNotificationService::sendsEveryStatusToTheTooltipAndTheWallpaper() {
    RecordingSink tray(NoticeChannel::Tray);
    RecordingSink wallpaper(NoticeChannel::Wallpaper);
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&tray);
    m_service->addSink(&wallpaper);
    m_service->addSink(&alert);

    m_service->setCurrentTrack(makeTrack());
    m_service->setContentClass(ContentClass::Music);

    m_service->report(makeStatus(core::StatusKind::PlainLyricsOnly));
    m_service->report(makeStatus(core::StatusKind::NetworkUnavailable));

    // Neither interrupts anybody, so both go everywhere except the alert.
    QCOMPARE(tray.count(), 2);
    QCOMPARE(wallpaper.count(), 2);
    QCOMPARE(alert.count(), 0);
}

void TestNotificationService::saysEachStatusOnlyOncePerTrack() {
    RecordingSink wallpaper(NoticeChannel::Wallpaper);
    m_service->addSink(&wallpaper);
    m_service->setCurrentTrack(makeTrack());

    m_service->report(makeStatus(core::StatusKind::PlainLyricsOnly));
    m_service->report(makeStatus(core::StatusKind::PlainLyricsOnly));
    m_service->report(makeStatus(core::StatusKind::PlainLyricsOnly));

    // A status does not change within a track, so repeating it says nothing.
    QCOMPARE(wallpaper.count(), 1);
}

void TestNotificationService::saysItAgainForANewTrack() {
    RecordingSink wallpaper(NoticeChannel::Wallpaper);
    m_service->addSink(&wallpaper);

    m_service->setCurrentTrack(makeTrack(QStringLiteral("First Song")));
    m_service->report(makeStatus(core::StatusKind::PlainLyricsOnly));
    QCOMPARE(wallpaper.count(), 1);

    m_service->setCurrentTrack(makeTrack(QStringLiteral("Second Song")));
    m_service->report(makeStatus(core::StatusKind::PlainLyricsOnly));
    QCOMPARE(wallpaper.count(), 2);
}

void TestNotificationService::alertsOnlyAboutMissingLyrics() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->setCurrentTrack(makeTrack());
    m_service->setContentClass(ContentClass::Music);

    m_service->report(makeStatus(core::StatusKind::PlainLyricsOnly));
    m_service->report(makeStatus(core::StatusKind::DurationMismatch));
    m_service->report(makeStatus(core::StatusKind::NetworkUnavailable));
    QCOMPARE(alert.count(), 0);

    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    QCOMPARE(alert.count(), 1);
    QCOMPARE(alert.notices().at(0).kind, core::StatusKind::LyricsNotFound);
    QVERIFY(alert.notices().at(0).offersManualSearch);
    QVERIFY(alert.notices().at(0).offersMuteArtist);
}

void TestNotificationService::alertsOnlyWhenTheTrackIsMusic_data() {
    QTest::addColumn<ContentClass>("contentClass");
    QTest::addColumn<int>("expectedAlerts");

    QTest::newRow("music") << ContentClass::Music << 1;
    QTest::newRow("not music") << ContentClass::NotMusic << 0;

    // Being told that a cooking video has no lyrics is worse than being told
    // nothing, so a guess is not good enough.
    QTest::newRow("uncertain") << ContentClass::Uncertain << 0;
}

void TestNotificationService::alertsOnlyWhenTheTrackIsMusic() {
    QFETCH(ContentClass, contentClass);
    QFETCH(int, expectedAlerts);

    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->setCurrentTrack(makeTrack());
    m_service->setContentClass(contentClass);

    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));

    QCOMPARE(alert.count(), expectedAlerts);
}

void TestNotificationService::doesNotAlertBeforeTheTrackIsClassified() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->setCurrentTrack(makeTrack());

    QVERIFY(!m_service->contentClass().has_value());
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));

    QCOMPARE(alert.count(), 0);
}

void TestNotificationService::releasesAHeldAlertOnceTheVerdictArrives() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->setCurrentTrack(makeTrack());

    // The lookup finishing before the classifier is the common order, so the
    // notification must not depend on which answers first.
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    QCOMPARE(alert.count(), 0);

    m_service->setContentClass(ContentClass::Music);
    QCOMPARE(alert.count(), 1);
}

void TestNotificationService::dropsAHeldAlertWhenTheVerdictIsNotMusic() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->setCurrentTrack(makeTrack());

    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    m_service->setContentClass(ContentClass::Uncertain);
    QCOMPARE(alert.count(), 0);

    // And a later verdict for the same track does not resurrect it either.
    m_service->setContentClass(ContentClass::Music);
    QCOMPARE(alert.count(), 0);
}

void TestNotificationService::dropsAHeldAlertWhenTheTrackChanges() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);

    m_service->setCurrentTrack(makeTrack(QStringLiteral("First Song")));
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));

    m_service->setCurrentTrack(makeTrack(QStringLiteral("Second Song")));
    m_service->setContentClass(ContentClass::Music);

    // The held alert was about a song that is no longer playing.
    QCOMPARE(alert.count(), 0);
}

void TestNotificationService::alertsAtMostOncePerTrack() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->setCurrentTrack(makeTrack());
    m_service->setContentClass(ContentClass::Music);

    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));

    QCOMPARE(alert.count(), 1);
}

void TestNotificationService::doesNotAlertTwiceAfterHolding() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->setCurrentTrack(makeTrack());

    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    m_service->setContentClass(ContentClass::Music);
    QCOMPARE(alert.count(), 1);

    // A second verdict, or a second report, must not produce a second
    // notification for the same track.
    m_service->setContentClass(ContentClass::Music);
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    QCOMPARE(alert.count(), 1);
}

void TestNotificationService::respectsTheNotificationSetting() {
    RecordingSink alert(NoticeChannel::Alert);
    RecordingSink wallpaper(NoticeChannel::Wallpaper);
    m_service->addSink(&alert);
    m_service->addSink(&wallpaper);

    QVERIFY(m_service->alertsEnabled());
    m_service->setAlertsEnabled(false);

    m_service->setCurrentTrack(makeTrack());
    m_service->setContentClass(ContentClass::Music);
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));

    // Switching notifications off silences what interrupts the user, and
    // nothing else: the wallpaper and the tooltip cost them nothing.
    QCOMPARE(alert.count(), 0);
    QCOMPARE(wallpaper.count(), 1);
}

void TestNotificationService::switchingAlertsBackOnDoesNotReplayWhatWasMissed() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->setAlertsEnabled(false);
    m_service->setCurrentTrack(makeTrack());

    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    m_service->setAlertsEnabled(true);
    m_service->setContentClass(ContentClass::Music);

    QCOMPARE(alert.count(), 0);
}

void TestNotificationService::respectsMutedArtists() {
    RecordingSink alert(NoticeChannel::Alert);
    RecordingSink wallpaper(NoticeChannel::Wallpaper);
    m_service->addSink(&alert);
    m_service->addSink(&wallpaper);

    m_service->muteArtist(QStringLiteral("First Artist"));
    QVERIFY(m_service->isArtistMuted(QStringLiteral("First Artist")));

    m_service->setCurrentTrack(makeTrack());
    m_service->setContentClass(ContentClass::Music);
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));

    QCOMPARE(alert.count(), 0);
    QCOMPARE(wallpaper.count(), 1);

    // Another artist is unaffected.
    const core::TrackInfo other =
        makeTrack(QStringLiteral("Second Song"), QStringLiteral("Second Artist"));
    m_service->setCurrentTrack(other);
    m_service->setContentClass(ContentClass::Music);
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound, other));

    QCOMPARE(alert.count(), 1);
}

void TestNotificationService::mutingIsCaseAndSpacingInsensitive() {
    m_service->setMutedArtists({QStringLiteral("  FIRST   artist ")});

    QVERIFY(m_service->isArtistMuted(QStringLiteral("First Artist")));
    QCOMPARE(m_service->mutedArtists(), QStringList({QStringLiteral("first artist")}));
}

void TestNotificationService::mutingAnArtistDropsAHeldAlert() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->setCurrentTrack(makeTrack());

    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    m_service->muteArtist(QStringLiteral("First Artist"));
    m_service->setContentClass(ContentClass::Music);

    QCOMPARE(alert.count(), 0);
}

void TestNotificationService::unmutingLetsAlertsThroughAgain() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);
    m_service->muteArtist(QStringLiteral("First Artist"));
    m_service->unmuteArtist(QStringLiteral("First Artist"));
    QVERIFY(!m_service->isArtistMuted(QStringLiteral("First Artist")));

    m_service->setCurrentTrack(makeTrack());
    m_service->setContentClass(ContentClass::Music);
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));

    QCOMPARE(alert.count(), 1);
}

void TestNotificationService::forwardsManualSearchFromASink() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);

    QSignalSpy spy(m_service.get(), &notifications::NotificationService::manualSearchRequested);
    QVERIFY(spy.isValid());

    alert.chooseManualSearch(makeTrack());

    // The application layer listens in one place, whichever sink offered it.
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).value<core::TrackInfo>().title, QStringLiteral("First Song"));
}

void TestNotificationService::mutesTheArtistWhenASinkReportsIt() {
    RecordingSink alert(NoticeChannel::Alert);
    m_service->addSink(&alert);

    QSignalSpy spy(m_service.get(), &notifications::NotificationService::artistMuted);

    alert.chooseMuteArtist(QStringLiteral("First Artist"));

    // The service applies it at once, so the next track by that artist is
    // already silent, and reports it so the setting can be saved.
    QVERIFY(m_service->isArtistMuted(QStringLiteral("First Artist")));
    QCOMPARE(spy.count(), 1);
}

void TestNotificationService::survivesASinkBeingDestroyed() {
    {
        RecordingSink alert(NoticeChannel::Alert);
        m_service->addSink(&alert);
        QCOMPARE(m_service->sinkCount(), 1);
    }

    QCOMPARE(m_service->sinkCount(), 0);

    m_service->setCurrentTrack(makeTrack());
    m_service->setContentClass(ContentClass::Music);
    m_service->report(makeStatus(core::StatusKind::LyricsNotFound));
    QVERIFY(true);
}

QTEST_GUILESS_MAIN(TestNotificationService)

#include "tst_notification_service.moc"
