#include "classifier/content_class.h"
#include "classifier/content_classifier.h"
#include "classifier/i_music_lookup.h"
#include "classifier/musicbrainz_response.h"
#include "core/track_info.h"

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QSignalSpy>
#include <QTest>

using namespace lw;
using classifier::ContentClass;

namespace {

core::TrackInfo uncertainTrack(const QString& title = QStringLiteral("First Song"),
                               const QString& artist = QStringLiteral("Some Channel")) {
    // Deliberately the shape the rules cannot settle: a browser, no album, no
    // channel-style artist, and a length a song could plausibly have.
    core::TrackInfo track;
    track.title = title;
    track.artist = artist;
    track.durationMs = 3 * 60 * 1000;
    track.sourceApp = QStringLiteral("chrome.exe");
    return track;
}

core::TrackInfo musicAppTrack() {
    core::TrackInfo track;
    track.title = QStringLiteral("First Song");
    track.artist = QStringLiteral("First Artist");
    track.sourceApp = QStringLiteral("Spotify.exe");
    return track;
}

// A database whose answers the test decides.
class StubLookup final : public classifier::IMusicLookup {
    Q_OBJECT

public:
    void lookup(quint64 requestId, const QString& artist, const QString& title) override {
        ++m_lookupCount;
        m_lastArtist = artist;
        m_lastTitle = title;
        m_waiting.append(requestId);
    }

    void cancel(quint64 requestId) override {
        m_cancelled.append(requestId);
        m_waiting.removeAll(requestId);
    }

    void answer(quint64 requestId, bool exists) {
        m_waiting.removeAll(requestId);
        emit lookupFinished(requestId, exists);
    }

    void fail(quint64 requestId) {
        m_waiting.removeAll(requestId);
        emit lookupFailed(requestId);
    }

    [[nodiscard]] int lookupCount() const {
        return m_lookupCount;
    }

    [[nodiscard]] const QString& lastArtist() const {
        return m_lastArtist;
    }

    [[nodiscard]] const QString& lastTitle() const {
        return m_lastTitle;
    }

    [[nodiscard]] const QList<quint64>& cancelled() const {
        return m_cancelled;
    }

private:
    int m_lookupCount = 0;
    QString m_lastArtist;
    QString m_lastTitle;
    QList<quint64> m_waiting;
    QList<quint64> m_cancelled;
};

}  // namespace

class TestContentClassifier : public QObject {
    Q_OBJECT

private slots:
    void answersFromTheRulesWithoutALookup();
    void staysUncertainWithoutADatabase();
    void asksTheDatabaseOnlyWhenTheRulesCannotDecide();
    void asksWithCleanedUpNames();
    void aFoundRecordingMeansMusic();
    void aMissingRecordingMeansNotMusic();
    void aFailedLookupLeavesItUncertain();
    void remembersAnAnswer();
    void doesNotRememberAFailure();
    void treatsTheSameSongFromTwoPlayersAsOneAnswer();
    void forgetsEverythingWhenAsked();
    void emptiesItsMemoryOnceItGrowsTooLarge();
    void cancellingStopsTheLookup();
    void ignoresAnAnswerToACancelledLookup();
    void survivesTheDatabaseBeingDestroyed();

    void readsRecordingSearchAnswers();
    void requiresAConfidentScore();
    void survivesUnreadableAnswers_data();
    void survivesUnreadableAnswers();
};

void TestContentClassifier::answersFromTheRulesWithoutALookup() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    QSignalSpy spy(&content, &classifier::ContentClassifier::classified);
    QVERIFY(spy.isValid());

    content.classify(1, musicAppTrack());

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).value<ContentClass>(), ContentClass::Music);
    QCOMPARE(lookup.lookupCount(), 0);
}

void TestContentClassifier::staysUncertainWithoutADatabase() {
    classifier::ContentClassifier content;
    QSignalSpy spy(&content, &classifier::ContentClassifier::classified);

    content.classify(1, uncertainTrack());

    // Without anything to ask, the honest answer is that we do not know.
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).value<ContentClass>(), ContentClass::Uncertain);
}

void TestContentClassifier::asksTheDatabaseOnlyWhenTheRulesCannotDecide() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    content.classify(1, musicAppTrack());
    QCOMPARE(lookup.lookupCount(), 0);

    content.classify(2, uncertainTrack());
    QCOMPARE(lookup.lookupCount(), 1);
}

void TestContentClassifier::asksWithCleanedUpNames() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    core::TrackInfo track = uncertainTrack(QStringLiteral("First Song (Official Audio)"));
    track.artist = QStringLiteral("Some Channel");
    // The marker makes the rules decide on their own, so take it out of the
    // title and leave the decoration that does not.
    track.title = QStringLiteral("First Song [HD] (feat. Second Artist)");

    content.classify(1, track);

    QCOMPARE(lookup.lastTitle(), QStringLiteral("First Song"));
    QCOMPARE(lookup.lastArtist(), QStringLiteral("Some Channel"));
}

void TestContentClassifier::aFoundRecordingMeansMusic() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    QSignalSpy spy(&content, &classifier::ContentClassifier::classified);
    content.classify(5, uncertainTrack());
    QCOMPARE(spy.count(), 0);

    lookup.answer(5, true);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toULongLong(), 5U);
    QCOMPARE(spy.at(0).at(1).value<ContentClass>(), ContentClass::Music);
}

void TestContentClassifier::aMissingRecordingMeansNotMusic() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    QSignalSpy spy(&content, &classifier::ContentClassifier::classified);
    content.classify(5, uncertainTrack());
    lookup.answer(5, false);

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).value<ContentClass>(), ContentClass::NotMusic);
}

void TestContentClassifier::aFailedLookupLeavesItUncertain() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    QSignalSpy spy(&content, &classifier::ContentClassifier::classified);
    content.classify(5, uncertainTrack());
    lookup.fail(5);

    // An unreachable service must not be able to declare something not music.
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).value<ContentClass>(), ContentClass::Uncertain);
}

void TestContentClassifier::remembersAnAnswer() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    QSignalSpy spy(&content, &classifier::ContentClassifier::classified);

    content.classify(1, uncertainTrack());
    lookup.answer(1, true);
    QCOMPARE(content.rememberedAnswerCount(), 1);

    content.classify(2, uncertainTrack());

    // The same track again is answered from memory, so the service is asked
    // once per song and not once per play.
    QCOMPARE(lookup.lookupCount(), 1);
    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.at(1).at(1).value<ContentClass>(), ContentClass::Music);
}

void TestContentClassifier::doesNotRememberAFailure() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    content.classify(1, uncertainTrack());
    lookup.fail(1);
    QCOMPARE(content.rememberedAnswerCount(), 0);

    content.classify(2, uncertainTrack());
    QCOMPARE(lookup.lookupCount(), 2);
}

void TestContentClassifier::treatsTheSameSongFromTwoPlayersAsOneAnswer() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    content.classify(1, uncertainTrack(QStringLiteral("First Song")));
    lookup.answer(1, true);

    // The same song announced with decoration and in another case is the same
    // song, so the remembered answer applies.
    content.classify(2, uncertainTrack(QStringLiteral("first song [HD]")));

    QCOMPARE(lookup.lookupCount(), 1);
    QCOMPARE(content.rememberedAnswerCount(), 1);
}

void TestContentClassifier::forgetsEverythingWhenAsked() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    content.classify(1, uncertainTrack());
    lookup.answer(1, true);
    QCOMPARE(content.rememberedAnswerCount(), 1);

    content.forgetAnswers();
    QCOMPARE(content.rememberedAnswerCount(), 0);

    content.classify(2, uncertainTrack());
    QCOMPARE(lookup.lookupCount(), 2);
}

void TestContentClassifier::emptiesItsMemoryOnceItGrowsTooLarge() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    const int overflow = classifier::ContentClassifier::kMaxRememberedAnswers + 5;
    for (int index = 0; index < overflow; ++index) {
        const auto requestId = static_cast<quint64>(index) + 1;
        content.classify(requestId, uncertainTrack(QStringLiteral("Song %1").arg(index)));
        lookup.answer(requestId, true);
    }

    // Answers cost one lookup each to recreate, so the simplest possible
    // bound is the right one; what matters is that it is bounded.
    QVERIFY(content.rememberedAnswerCount() <=
            classifier::ContentClassifier::kMaxRememberedAnswers);
    QVERIFY(content.rememberedAnswerCount() > 0);
}

void TestContentClassifier::cancellingStopsTheLookup() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    QSignalSpy spy(&content, &classifier::ContentClassifier::classified);
    content.classify(9, uncertainTrack());
    content.cancel(9);

    QCOMPARE(lookup.cancelled(), QList<quint64>({9}));
    QCOMPARE(spy.count(), 0);
}

void TestContentClassifier::ignoresAnAnswerToACancelledLookup() {
    StubLookup lookup;
    classifier::ContentClassifier content;
    content.setMusicLookup(&lookup);

    QSignalSpy spy(&content, &classifier::ContentClassifier::classified);
    content.classify(9, uncertainTrack());
    content.cancel(9);

    // A reply for a track that is no longer playing is dropped, and nothing
    // about it is remembered.
    lookup.answer(9, true);
    QCOMPARE(spy.count(), 0);
    QCOMPARE(content.rememberedAnswerCount(), 0);
}

void TestContentClassifier::survivesTheDatabaseBeingDestroyed() {
    classifier::ContentClassifier content;

    {
        StubLookup lookup;
        content.setMusicLookup(&lookup);
    }

    QSignalSpy spy(&content, &classifier::ContentClassifier::classified);
    content.classify(1, uncertainTrack());

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).value<ContentClass>(), ContentClass::Uncertain);
}

void TestContentClassifier::readsRecordingSearchAnswers() {
    const QByteArray json =
        QByteArrayLiteral(R"({"count":1,"recordings":[{"title":"First Song","score":100,)"
                          R"("artist-credit":[{"artist":{"name":"First Artist"}}]}]})");

    const QList<classifier::MusicBrainzRecording> recordings =
        classifier::parseMusicBrainzRecordings(json);

    QCOMPARE(recordings.size(), 1);
    QCOMPARE(recordings.at(0).title, QStringLiteral("First Song"));
    QCOMPARE(recordings.at(0).artist, QStringLiteral("First Artist"));
    QCOMPARE(recordings.at(0).score, 100);
    QVERIFY(classifier::hasConfidentMatch(recordings));
}

void TestContentClassifier::requiresAConfidentScore() {
    // A search always answers with the nearest thing in the database, so a
    // weak score is the database reaching rather than recognising.
    const QByteArray weak =
        QByteArrayLiteral(R"({"recordings":[{"title":"Something else","score":42}]})");

    QVERIFY(!classifier::hasConfidentMatch(classifier::parseMusicBrainzRecordings(weak)));

    const QByteArray mixed =
        QByteArrayLiteral(R"({"recordings":[{"title":"Something else","score":42},)"
                          R"({"title":"First Song","score":90}]})");

    QVERIFY(classifier::hasConfidentMatch(classifier::parseMusicBrainzRecordings(mixed)));
}

void TestContentClassifier::survivesUnreadableAnswers_data() {
    QTest::addColumn<QByteArray>("json");

    QTest::newRow("empty") << QByteArray{};
    QTest::newRow("truncated") << QByteArrayLiteral(R"({"recordings":[{"title")");
    QTest::newRow("not json") << QByteArrayLiteral("<html>503</html>");
    QTest::newRow("no recordings") << QByteArrayLiteral(R"({"count":0,"recordings":[]})");
    QTest::newRow("recordings without titles")
        << QByteArrayLiteral(R"({"recordings":[{"score":100}]})");
    QTest::newRow("wrong types") << QByteArrayLiteral(R"({"recordings":"many"})");
}

void TestContentClassifier::survivesUnreadableAnswers() {
    QFETCH(QByteArray, json);

    const QList<classifier::MusicBrainzRecording> recordings =
        classifier::parseMusicBrainzRecordings(json);
    QVERIFY(!classifier::hasConfidentMatch(recordings));
}

QTEST_GUILESS_MAIN(TestContentClassifier)

#include "tst_content_classifier.moc"
