#include "app/search_model.h"
#include "core/enums.h"
#include "core/lyrics_result.h"
#include "lyrics/lrclib_response.h"

#include <QObject>
#include <QSignalSpy>
#include <QTest>

using lw::app::SearchModel;
using lw::lyrics::LrclibCandidate;

namespace {

LrclibCandidate makeCandidate(const QString& title,
                              qint64 durationMs,
                              bool synced,
                              bool instrumental = false) {
    LrclibCandidate candidate;
    candidate.trackName = title;
    candidate.artistName = QStringLiteral("First Artist");
    candidate.albumName = QStringLiteral("Placeholder Album");
    candidate.durationMs = durationMs;
    candidate.instrumental = instrumental;

    if (!instrumental) {
        candidate.plainLyrics = QStringLiteral("First line\n\nSecond line\nThird line\n"
                                               "Fourth line\nFifth line\nSixth line");
        if (synced) {
            candidate.syncedLyrics = QStringLiteral("[00:01.00]First line\n[00:05.00]Second line");
        }
    }

    return candidate;
}

QVariant valueAt(const SearchModel& model, int row, SearchModel::Role role) {
    return model.data(model.index(row), role);
}

}  // namespace

class TestSearchModel : public QObject {
    Q_OBJECT

private slots:
    void init();

    void startsEmpty();
    void exposesEveryRoleTheListDraws();
    void holdsTheCandidatesGiven();
    void leavesOutWhatCannotBeShown();
    void clearsOnRequest();
    void reportsItsCount();

    void formatsDurations_data();
    void formatsDurations();

    void saysHowFarAVersionIsFromTheTrack_data();
    void saysHowFarAVersionIsFromTheTrack();
    void saysNothingAboutDistanceWithoutADuration();
    void revisitsTheDistanceWhenTheTrackChanges();

    void buildsTheChosenResult();
    void prefersSyncedWordsWhenAVersionHasThem();
    void dropsTheDurationWarningFromAChosenVersion();
    void refusesARowThatIsNotThere();

    void previewsEnoughWordsToRecogniseAVersion();

private:
    SearchModel m_model;
};

void TestSearchModel::init() {
    m_model.clear();
    m_model.setReferenceDurationMs(0);
}

void TestSearchModel::startsEmpty() {
    QCOMPARE(m_model.rowCount(), 0);
    QCOMPARE(m_model.referenceDurationMs(), 0);
}

void TestSearchModel::exposesEveryRoleTheListDraws() {
    const QHash<int, QByteArray> names = m_model.roleNames();

    // The list is the point of the window, so every column it draws has to
    // reach the QML by name.
    QVERIFY(names.values().contains(QByteArrayLiteral("title")));
    QVERIFY(names.values().contains(QByteArrayLiteral("artist")));
    QVERIFY(names.values().contains(QByteArrayLiteral("album")));
    QVERIFY(names.values().contains(QByteArrayLiteral("duration")));
    QVERIFY(names.values().contains(QByteArrayLiteral("durationDelta")));
    QVERIFY(names.values().contains(QByteArrayLiteral("synced")));
    QVERIFY(names.values().contains(QByteArrayLiteral("preview")));
}

void TestSearchModel::holdsTheCandidatesGiven() {
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, true)});

    QCOMPARE(m_model.rowCount(), 1);
    QCOMPARE(valueAt(m_model, 0, SearchModel::TitleRole).toString(), QStringLiteral("First Song"));
    QCOMPARE(valueAt(m_model, 0, SearchModel::ArtistRole).toString(),
             QStringLiteral("First Artist"));
    QCOMPARE(valueAt(m_model, 0, SearchModel::AlbumRole).toString(),
             QStringLiteral("Placeholder Album"));
    QVERIFY(valueAt(m_model, 0, SearchModel::SyncedRole).toBool());
}

void TestSearchModel::leavesOutWhatCannotBeShown() {
    m_model.setCandidates({
        makeCandidate(QStringLiteral("An instrumental"), 185000, true, true),
        LrclibCandidate{},
        makeCandidate(QStringLiteral("First Song"), 185000, true),
    });

    // Offering a version with nothing to show would waste the one decision
    // the user came here to make.
    QCOMPARE(m_model.rowCount(), 1);
    QCOMPARE(valueAt(m_model, 0, SearchModel::TitleRole).toString(), QStringLiteral("First Song"));
}

void TestSearchModel::clearsOnRequest() {
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, true)});
    m_model.clear();

    QCOMPARE(m_model.rowCount(), 0);
}

void TestSearchModel::reportsItsCount() {
    QSignalSpy spy(&m_model, &SearchModel::countChanged);
    QVERIFY(spy.isValid());

    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, true)});
    QCOMPARE(spy.count(), 1);

    m_model.clear();
    QCOMPARE(spy.count(), 2);
}

void TestSearchModel::formatsDurations_data() {
    QTest::addColumn<qint64>("durationMs");
    QTest::addColumn<QString>("expected");

    QTest::newRow("three minutes") << qint64{185000} << QStringLiteral("3:05");
    QTest::newRow("under a minute") << qint64{42000} << QStringLiteral("0:42");
    QTest::newRow("padded seconds") << qint64{125000} << QStringLiteral("2:05");
    QTest::newRow("over an hour") << qint64{3725000} << QStringLiteral("62:05");
    QTest::newRow("unknown") << qint64{0} << QStringLiteral("unknown");
    QTest::newRow("nonsense") << qint64{-5} << QStringLiteral("unknown");
}

void TestSearchModel::formatsDurations() {
    QFETCH(qint64, durationMs);
    QFETCH(QString, expected);

    QCOMPARE(SearchModel::formatDuration(durationMs), expected);
}

void TestSearchModel::saysHowFarAVersionIsFromTheTrack_data() {
    QTest::addColumn<qint64>("candidateMs");
    QTest::addColumn<QString>("expected");

    QTest::newRow("exactly") << qint64{185000} << QStringLiteral("matches this track");
    QTest::newRow("within tolerance") << qint64{186500} << QStringLiteral("matches this track");
    QTest::newRow("longer") << qint64{197000} << QStringLiteral("+12 s");
    QTest::newRow("shorter") << qint64{173000} << QStringLiteral("-12 s");
}

void TestSearchModel::saysHowFarAVersionIsFromTheTrack() {
    QFETCH(qint64, candidateMs);
    QFETCH(QString, expected);

    // Said in words, because the whole reason to show a duration is to judge
    // whether it is the same recording, and subtracting is the user's job
    // only if nobody does it for them.
    m_model.setReferenceDurationMs(185000);
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), candidateMs, true)});

    QCOMPARE(valueAt(m_model, 0, SearchModel::DurationDeltaRole).toString(), expected);
}

void TestSearchModel::saysNothingAboutDistanceWithoutADuration() {
    m_model.setReferenceDurationMs(0);
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, true)});
    QVERIFY(valueAt(m_model, 0, SearchModel::DurationDeltaRole).toString().isEmpty());

    m_model.setReferenceDurationMs(185000);
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 0, true)});
    QVERIFY(valueAt(m_model, 0, SearchModel::DurationDeltaRole).toString().isEmpty());
}

void TestSearchModel::revisitsTheDistanceWhenTheTrackChanges() {
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, true)});

    QSignalSpy spy(&m_model, &SearchModel::dataChanged);
    QVERIFY(spy.isValid());

    m_model.setReferenceDurationMs(185000);

    // Only the distance changed, so only that is redrawn.
    QCOMPARE(spy.count(), 1);
    QCOMPARE(valueAt(m_model, 0, SearchModel::DurationDeltaRole).toString(),
             QStringLiteral("matches this track"));
}

void TestSearchModel::buildsTheChosenResult() {
    m_model.setReferenceDurationMs(185000);
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, true)});

    const lw::core::LyricsResult result = m_model.resultAt(0);

    QVERIFY(result.found());
    QCOMPARE(result.kind(), lw::core::LyricsKind::Synced);
    QCOMPARE(result.providerId, QStringLiteral("manual"));
}

void TestSearchModel::prefersSyncedWordsWhenAVersionHasThem() {
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, false)});
    QCOMPARE(m_model.resultAt(0).kind(), lw::core::LyricsKind::Plain);

    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, true)});
    QCOMPARE(m_model.resultAt(0).kind(), lw::core::LyricsKind::Synced);
}

void TestSearchModel::dropsTheDurationWarningFromAChosenVersion() {
    m_model.setReferenceDurationMs(185000);
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 600000, true)});

    // The duration is wildly different, and the user looked at it and chose
    // this anyway. Warning them about it afterwards would be telling them
    // something they already decided.
    QVERIFY(!m_model.resultAt(0).durationMismatch);
}

void TestSearchModel::refusesARowThatIsNotThere() {
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, true)});

    QVERIFY(!m_model.resultAt(-1).found());
    QVERIFY(!m_model.resultAt(99).found());
}

void TestSearchModel::previewsEnoughWordsToRecogniseAVersion() {
    m_model.setCandidates({makeCandidate(QStringLiteral("First Song"), 185000, true)});

    const QString preview = valueAt(m_model, 0, SearchModel::PreviewRole).toString();
    const QStringList lines = preview.split(QLatin1Char('\n'));

    // Enough to tell two versions apart, few enough that the list does not
    // become a wall of text. The blank line in the words is skipped rather
    // than spent.
    QCOMPARE(lines.size(), 4);
    QCOMPARE(lines.at(0), QStringLiteral("First line"));
    QCOMPARE(lines.at(1), QStringLiteral("Second line"));
}

QTEST_GUILESS_MAIN(TestSearchModel)

#include "tst_search_model.moc"
