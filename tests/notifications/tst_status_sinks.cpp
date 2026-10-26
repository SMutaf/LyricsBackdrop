#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"
#include "notifications/notice.h"
#include "notifications/status_notices.h"
#include "notifications/tray_status_sink.h"
#include "notifications/wallpaper_status_sink.h"

#include <QObject>
#include <QSignalSpy>
#include <QStringList>
#include <QTest>

using namespace lw;
using notifications::Notice;
using notifications::NoticeChannel;
using notifications::NoticeStyle;

namespace {

core::TrackInfo makeTrack(const QString& title = QStringLiteral("First Song"),
                          const QString& artist = QStringLiteral("First Artist")) {
    core::TrackInfo track;
    track.title = title;
    track.artist = artist;
    return track;
}

Notice noticeFor(core::StatusKind kind) {
    core::StatusEvent status;
    status.kind = kind;
    status.track = makeTrack();
    return notifications::makeNotice(status);
}

core::LyricsResult syncedResult() {
    core::LyricsResult result;
    result.document = core::LyricsDocument::synced({{1000, QStringLiteral("First line")}});
    result.providerId = QStringLiteral("lrclib");
    return result;
}

}  // namespace

class TestStatusSinks : public QObject {
    Q_OBJECT

private slots:
    void derivesAStatusFromAResult_data();
    void derivesAStatusFromAResult();
    void saysNothingAboutLyricsThatAreFine();
    void prefersTheMismatchOverTheUnsyncedNote();

    void describesEveryStatus_data();
    void describesEveryStatus();
    void offersActionsOnlyWhereTheyHelp();

    void trayShowsTheApplicationNameWhenIdle();
    void trayShowsTheTrack();
    void trayShowsTheTrackWithoutAnArtist();
    void trayAppendsTheLatestStatus();
    void trayForgetsTheStatusOnANewTrack();
    void traySignalsOnlyRealChanges();

    void wallpaperShowsATransientMessage();
    void wallpaperFadesATransientMessage();
    void wallpaperRestartsTheFadeForANewerMessage();
    void wallpaperKeepsPersistentTags();
    void wallpaperDoesNotRepeatATag();
    void wallpaperClearsEverythingOnANewTrack();
    void wallpaperReportsItsChannel();
};

void TestStatusSinks::derivesAStatusFromAResult_data() {
    QTest::addColumn<core::LyricsResult>("result");
    QTest::addColumn<core::StatusKind>("expected");

    QTest::newRow("nothing found") << core::LyricsResult::notFound(QStringLiteral("lrclib"))
                                   << core::StatusKind::LyricsNotFound;

    core::LyricsResult plain;
    plain.document = core::LyricsDocument::plain(QStringLiteral("First line"));
    QTest::newRow("plain only") << plain << core::StatusKind::PlainLyricsOnly;

    core::LyricsResult mismatched = syncedResult();
    mismatched.durationMismatch = true;
    QTest::newRow("duration mismatch") << mismatched << core::StatusKind::DurationMismatch;
}

void TestStatusSinks::derivesAStatusFromAResult() {
    QFETCH(core::LyricsResult, result);
    QFETCH(core::StatusKind, expected);

    const auto status = notifications::statusForResult(makeTrack(), result);
    QVERIFY(status.has_value());
    QCOMPARE(status->kind, expected);
    QCOMPARE(status->track.title, QStringLiteral("First Song"));
}

void TestStatusSinks::saysNothingAboutLyricsThatAreFine() {
    // Synced lyrics that fit the track need no explanation.
    QVERIFY(!notifications::statusForResult(makeTrack(), syncedResult()).has_value());
}

void TestStatusSinks::prefersTheMismatchOverTheUnsyncedNote() {
    core::LyricsResult result;
    result.document = core::LyricsDocument::plain(QStringLiteral("First line"));
    result.durationMismatch = true;

    // Both apply, and the mismatch is the more useful thing to say: it
    // explains lyrics that drift, which is what a user notices first.
    const auto status = notifications::statusForResult(makeTrack(), result);
    QVERIFY(status.has_value());
    QCOMPARE(status->kind, core::StatusKind::DurationMismatch);
}

void TestStatusSinks::describesEveryStatus_data() {
    QTest::addColumn<core::StatusKind>("kind");
    QTest::addColumn<NoticeStyle>("expectedStyle");
    QTest::addColumn<bool>("expectsTag");

    QTest::newRow("not found") << core::StatusKind::LyricsNotFound << NoticeStyle::Transient
                               << false;
    QTest::newRow("plain only") << core::StatusKind::PlainLyricsOnly << NoticeStyle::Persistent
                                << true;
    QTest::newRow("duration mismatch")
        << core::StatusKind::DurationMismatch << NoticeStyle::Persistent << true;
    QTest::newRow("network unavailable")
        << core::StatusKind::NetworkUnavailable << NoticeStyle::Transient << false;
}

void TestStatusSinks::describesEveryStatus() {
    QFETCH(core::StatusKind, kind);
    QFETCH(NoticeStyle, expectedStyle);
    QFETCH(bool, expectsTag);

    const Notice notice = noticeFor(kind);

    QVERIFY(!notice.text.isEmpty());
    QCOMPARE(notice.kind, kind);
    QCOMPARE(notice.style, expectedStyle);
    QCOMPARE(!notice.tag.isEmpty(), expectsTag);
}

void TestStatusSinks::offersActionsOnlyWhereTheyHelp() {
    const Notice notFound = noticeFor(core::StatusKind::LyricsNotFound);
    QVERIFY(notFound.offersManualSearch);
    QVERIFY(notFound.offersMuteArtist);

    // Searching by hand cannot help with any of the others.
    for (const core::StatusKind kind : {core::StatusKind::PlainLyricsOnly,
                                        core::StatusKind::DurationMismatch,
                                        core::StatusKind::NetworkUnavailable}) {
        const Notice notice = noticeFor(kind);
        QVERIFY(!notice.offersManualSearch);
        QVERIFY(!notice.offersMuteArtist);
    }
}

void TestStatusSinks::trayShowsTheApplicationNameWhenIdle() {
    const notifications::TrayStatusSink tray;
    QCOMPARE(tray.channel(), NoticeChannel::Tray);
    QCOMPARE(tray.tooltip(), QStringLiteral("lyrics-wallpaper"));
}

void TestStatusSinks::trayShowsTheTrack() {
    notifications::TrayStatusSink tray;
    tray.trackChanged(makeTrack());

    QCOMPARE(tray.tooltip(), QStringLiteral("First Song — First Artist"));
}

void TestStatusSinks::trayShowsTheTrackWithoutAnArtist() {
    notifications::TrayStatusSink tray;
    tray.trackChanged(makeTrack(QStringLiteral("First Song"), QString{}));

    QCOMPARE(tray.tooltip(), QStringLiteral("First Song"));
}

void TestStatusSinks::trayAppendsTheLatestStatus() {
    notifications::TrayStatusSink tray;
    tray.trackChanged(makeTrack());
    tray.present(noticeFor(core::StatusKind::PlainLyricsOnly));

    const QStringList lines = tray.tooltip().split(QLatin1Char('\n'));
    QCOMPARE(lines.size(), 2);
    QCOMPARE(lines.at(0), QStringLiteral("First Song — First Artist"));
    QCOMPARE(lines.at(1), QStringLiteral("Only unsynced lyrics found"));

    // Only the latest status is shown, not a history.
    tray.present(noticeFor(core::StatusKind::NetworkUnavailable));
    QCOMPARE(tray.tooltip().split(QLatin1Char('\n')).size(), 2);
}

void TestStatusSinks::trayForgetsTheStatusOnANewTrack() {
    notifications::TrayStatusSink tray;
    tray.trackChanged(makeTrack());
    tray.present(noticeFor(core::StatusKind::PlainLyricsOnly));

    tray.trackChanged(makeTrack(QStringLiteral("Second Song")));

    QCOMPARE(tray.tooltip(), QStringLiteral("Second Song — First Artist"));
}

void TestStatusSinks::traySignalsOnlyRealChanges() {
    notifications::TrayStatusSink tray;
    QSignalSpy spy(&tray, &notifications::TrayStatusSink::tooltipChanged);
    QVERIFY(spy.isValid());

    tray.trackChanged(makeTrack());
    QCOMPARE(spy.count(), 1);

    tray.trackChanged(makeTrack());
    QCOMPARE(spy.count(), 1);

    tray.present(noticeFor(core::StatusKind::PlainLyricsOnly));
    QCOMPARE(spy.count(), 2);

    tray.present(noticeFor(core::StatusKind::PlainLyricsOnly));
    QCOMPARE(spy.count(), 2);
}

void TestStatusSinks::wallpaperShowsATransientMessage() {
    notifications::WallpaperStatusSink wallpaper;
    QCOMPARE(wallpaper.channel(), NoticeChannel::Wallpaper);
    QCOMPARE(wallpaper.transientVisibleMs(), notifications::kTransientVisibleMs);

    QSignalSpy spy(&wallpaper, &notifications::WallpaperStatusSink::transientMessageChanged);
    wallpaper.present(noticeFor(core::StatusKind::LyricsNotFound));

    QCOMPARE(wallpaper.transientMessage(), QStringLiteral("No lyrics found"));
    QVERIFY(wallpaper.tags().isEmpty());
    QCOMPARE(spy.count(), 1);
}

void TestStatusSinks::wallpaperFadesATransientMessage() {
    notifications::WallpaperStatusSink wallpaper;
    wallpaper.setTransientVisibleMs(60);

    QSignalSpy spy(&wallpaper, &notifications::WallpaperStatusSink::transientMessageChanged);
    wallpaper.present(noticeFor(core::StatusKind::LyricsNotFound));
    QVERIFY(!wallpaper.transientMessage().isEmpty());

    QVERIFY(spy.wait(2000));
    QCOMPARE(spy.count(), 2);
    QVERIFY(wallpaper.transientMessage().isEmpty());
}

void TestStatusSinks::wallpaperRestartsTheFadeForANewerMessage() {
    notifications::WallpaperStatusSink wallpaper;
    wallpaper.setTransientVisibleMs(200);

    wallpaper.present(noticeFor(core::StatusKind::LyricsNotFound));
    QTest::qWait(120);

    // The newer message gets its full time on screen rather than inheriting
    // what was left of the previous one.
    wallpaper.present(noticeFor(core::StatusKind::NetworkUnavailable));
    QTest::qWait(120);
    QVERIFY(!wallpaper.transientMessage().isEmpty());

    QTest::qWait(150);
    QVERIFY(wallpaper.transientMessage().isEmpty());
}

void TestStatusSinks::wallpaperKeepsPersistentTags() {
    notifications::WallpaperStatusSink wallpaper;
    wallpaper.setTransientVisibleMs(30);

    QSignalSpy spy(&wallpaper, &notifications::WallpaperStatusSink::tagsChanged);
    wallpaper.present(noticeFor(core::StatusKind::PlainLyricsOnly));
    wallpaper.present(noticeFor(core::StatusKind::DurationMismatch));

    QCOMPARE(spy.count(), 2);
    QCOMPARE(wallpaper.tags(),
             QStringList({QStringLiteral("not synced"), QStringLiteral("timing may be off")}));

    // Tags describe the lyrics on screen, so they do not fade.
    QTest::qWait(120);
    QCOMPARE(wallpaper.tags().size(), 2);
}

void TestStatusSinks::wallpaperDoesNotRepeatATag() {
    notifications::WallpaperStatusSink wallpaper;
    QSignalSpy spy(&wallpaper, &notifications::WallpaperStatusSink::tagsChanged);

    wallpaper.present(noticeFor(core::StatusKind::PlainLyricsOnly));
    wallpaper.present(noticeFor(core::StatusKind::PlainLyricsOnly));

    QCOMPARE(spy.count(), 1);
    QCOMPARE(wallpaper.tags().size(), 1);
}

void TestStatusSinks::wallpaperClearsEverythingOnANewTrack() {
    notifications::WallpaperStatusSink wallpaper;
    wallpaper.present(noticeFor(core::StatusKind::PlainLyricsOnly));
    wallpaper.present(noticeFor(core::StatusKind::LyricsNotFound));
    QVERIFY(!wallpaper.tags().isEmpty());
    QVERIFY(!wallpaper.transientMessage().isEmpty());

    wallpaper.trackChanged(makeTrack(QStringLiteral("Second Song")));

    QVERIFY(wallpaper.tags().isEmpty());
    QVERIFY(wallpaper.transientMessage().isEmpty());
}

void TestStatusSinks::wallpaperReportsItsChannel() {
    const notifications::WallpaperStatusSink wallpaper;
    QCOMPARE(wallpaper.channel(), NoticeChannel::Wallpaper);
}

QTEST_GUILESS_MAIN(TestStatusSinks)

#include "tst_status_sinks.moc"
