#include "core/lyrics_document.h"
#include "core/lyrics_line.h"
#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"

#include <QList>
#include <QObject>
#include <QTest>

using namespace lw::core;

class TestModels : public QObject {
    Q_OBJECT

private slots:
    void trackInfoIsEmptyWithoutTitleAndArtist();
    void trackInfoComparesAllFields();

    void emptyDocumentHasNoKind();
    void syncedDocumentSortsLinesByTimestamp();
    void syncedDocumentKeepsOrderOfEqualTimestamps();
    void syncedDocumentFromEmptyLineListIsEmpty();
    void plainDocumentKeepsText();
    void plainDocumentFromEmptyTextIsEmpty();

    void notFoundResultReportsNothingFound();
    void foundResultExposesDocumentKind();
    void durationMismatchIsIndependentOfFinding();

    void statusEventCarriesItsTrack();
};

void TestModels::trackInfoIsEmptyWithoutTitleAndArtist() {
    QVERIFY(TrackInfo{}.isEmpty());

    TrackInfo albumOnly;
    albumOnly.album = QStringLiteral("Placeholder Album");
    albumOnly.durationMs = 180000;
    QVERIFY(albumOnly.isEmpty());

    TrackInfo titleOnly;
    titleOnly.title = QStringLiteral("First Song");
    QVERIFY(!titleOnly.isEmpty());

    TrackInfo artistOnly;
    artistOnly.artist = QStringLiteral("First Artist");
    QVERIFY(!artistOnly.isEmpty());
}

void TestModels::trackInfoComparesAllFields() {
    const TrackInfo left{QStringLiteral("First Song"),
                         QStringLiteral("First Artist"),
                         QStringLiteral("Placeholder Album"),
                         180000,
                         QStringLiteral("Placeholder Player")};
    TrackInfo right = left;
    QCOMPARE(left, right);

    right.durationMs = 180001;
    QVERIFY(left != right);

    right = left;
    right.sourceApp = QStringLiteral("Another Player");
    QVERIFY(left != right);
}

void TestModels::emptyDocumentHasNoKind() {
    const LyricsDocument document;
    QCOMPARE(document.kind(), LyricsKind::None);
    QVERIFY(document.isEmpty());
    QVERIFY(document.lines().isEmpty());
    QVERIFY(document.plainText().isEmpty());
}

void TestModels::syncedDocumentSortsLinesByTimestamp() {
    const QList<LyricsLine> unsorted{
        {3000, QStringLiteral("Third line")},
        {1000, QStringLiteral("First line")},
        {2000, QStringLiteral("Second line")},
    };

    const LyricsDocument document = LyricsDocument::synced(unsorted);

    QCOMPARE(document.kind(), LyricsKind::Synced);
    QVERIFY(!document.isEmpty());
    QVERIFY(document.plainText().isEmpty());
    QCOMPARE(document.lines().size(), 3);
    QCOMPARE(document.lines().at(0).timeMs, 1000);
    QCOMPARE(document.lines().at(0).text, QStringLiteral("First line"));
    QCOMPARE(document.lines().at(1).timeMs, 2000);
    QCOMPARE(document.lines().at(2).timeMs, 3000);
}

void TestModels::syncedDocumentKeepsOrderOfEqualTimestamps() {
    const QList<LyricsLine> lines{
        {1000, QStringLiteral("First line")},
        {1000, QStringLiteral("Second line")},
        {1000, QStringLiteral("Third line")},
    };

    const LyricsDocument document = LyricsDocument::synced(lines);

    QCOMPARE(document.lines().size(), 3);
    QCOMPARE(document.lines().at(0).text, QStringLiteral("First line"));
    QCOMPARE(document.lines().at(1).text, QStringLiteral("Second line"));
    QCOMPARE(document.lines().at(2).text, QStringLiteral("Third line"));
}

void TestModels::syncedDocumentFromEmptyLineListIsEmpty() {
    const LyricsDocument document = LyricsDocument::synced({});
    QCOMPARE(document.kind(), LyricsKind::None);
    QVERIFY(document.isEmpty());
}

void TestModels::plainDocumentKeepsText() {
    const LyricsDocument document =
        LyricsDocument::plain(QStringLiteral("First line\nSecond line"));

    QCOMPARE(document.kind(), LyricsKind::Plain);
    QVERIFY(!document.isEmpty());
    QVERIFY(document.lines().isEmpty());
    QCOMPARE(document.plainText(), QStringLiteral("First line\nSecond line"));
}

void TestModels::plainDocumentFromEmptyTextIsEmpty() {
    const LyricsDocument document = LyricsDocument::plain(QString{});
    QCOMPARE(document.kind(), LyricsKind::None);
    QVERIFY(document.isEmpty());
}

void TestModels::notFoundResultReportsNothingFound() {
    const LyricsResult result = LyricsResult::notFound(QStringLiteral("placeholder-provider"));

    QVERIFY(!result.found());
    QCOMPARE(result.kind(), LyricsKind::None);
    QCOMPARE(result.providerId, QStringLiteral("placeholder-provider"));
    QVERIFY(!result.durationMismatch);
}

void TestModels::foundResultExposesDocumentKind() {
    LyricsResult result;
    result.document = LyricsDocument::synced({{0, QStringLiteral("First line")}});
    result.providerId = QStringLiteral("placeholder-provider");

    QVERIFY(result.found());
    QCOMPARE(result.kind(), LyricsKind::Synced);

    result.document = LyricsDocument::plain(QStringLiteral("First line"));
    QVERIFY(result.found());
    QCOMPARE(result.kind(), LyricsKind::Plain);
}

void TestModels::durationMismatchIsIndependentOfFinding() {
    LyricsResult result;
    result.document = LyricsDocument::synced({{0, QStringLiteral("First line")}});
    result.durationMismatch = true;

    QVERIFY(result.found());
    QVERIFY(result.durationMismatch);
}

void TestModels::statusEventCarriesItsTrack() {
    TrackInfo track;
    track.title = QStringLiteral("First Song");
    track.artist = QStringLiteral("First Artist");

    const StatusEvent event{
        StatusKind::DurationMismatch, track, QStringLiteral("closest version used")};

    QCOMPARE(event.kind, StatusKind::DurationMismatch);
    QCOMPARE(event.track.title, QStringLiteral("First Song"));
    QCOMPARE(event.detail, QStringLiteral("closest version used"));
    QCOMPARE(StatusEvent{}.kind, StatusKind::LyricsNotFound);
}

QTEST_GUILESS_MAIN(TestModels)

#include "tst_models.moc"
