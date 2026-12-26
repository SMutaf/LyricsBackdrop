#include "core/enums.h"
#include "core/i_lyrics_provider.h"
#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"
#include "lyrics/lrclib_client.h"

#include <QByteArray>
#include <QByteArrayList>
#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QTimer>

#include <memory>

using lw::lyrics::LrclibClient;

namespace {

// One scripted answer from the fake service.
struct Response {
    int status = 200;
    QByteArray body;
    int delayMs = 0;
};

// A stand-in for LRCLIB. It answers what the test told it to, in order, and
// records what it was asked, which is how the tests below tell a retry from a
// request that was never sent.
class FakeService final : public QTcpServer {
public:
    explicit FakeService(QObject* parent = nullptr) : QTcpServer(parent) {}

    void willAnswer(const Response& response) {
        m_responses.append(response);
    }

    [[nodiscard]] QStringList targets() const {
        return m_targets;
    }

    [[nodiscard]] QString baseUrl() const {
        return QStringLiteral("http://127.0.0.1:%1").arg(serverPort());
    }

protected:
    void incomingConnection(qintptr handle) override {
        auto* socket = new QTcpSocket(this);
        if (!socket->setSocketDescriptor(handle)) {
            socket->deleteLater();
            return;
        }

        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { onReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    }

private:
    void onReadyRead(QTcpSocket* socket) {
        QByteArray& buffer = m_buffers[socket];
        buffer.append(socket->readAll());
        if (!buffer.contains("\r\n\r\n")) {
            return;  // still arriving
        }

        const QByteArray head = m_buffers.take(socket);
        const QByteArrayList line = head.left(head.indexOf("\r\n")).split(' ');
        if (line.size() >= 2) {
            m_targets.append(QString::fromUtf8(line.at(1)));
        }

        // Running out of scripted answers is the test's own mistake, so it
        // says so rather than leaving the client to hit its timeout.
        const Response response = m_responses.isEmpty()
                                      ? Response{500, QByteArrayLiteral("nothing scripted"), 0}
                                      : m_responses.takeFirst();

        QTimer::singleShot(response.delayMs, socket, [socket, response] {
            if (socket->state() != QAbstractSocket::ConnectedState) {
                return;
            }

            // Closed rather than kept alive, so the scripted answers stay in
            // step with the requests the client actually sent.
            QByteArray out = "HTTP/1.1 " + QByteArray::number(response.status) + " Scripted\r\n";
            out += "Content-Type: application/json\r\n";
            out += "Content-Length: " + QByteArray::number(response.body.size()) + "\r\n";
            out += "Connection: close\r\n\r\n";
            out += response.body;

            socket->write(out);
            socket->disconnectFromHost();
        });
    }

    QList<Response> m_responses;
    QStringList m_targets;
    QHash<QTcpSocket*, QByteArray> m_buffers;
};

// Invented words throughout: a test must never carry real lyrics.
const QByteArray kOneTrack =
    QByteArrayLiteral(R"({"trackName":"First Song","artistName":"First Artist",)"
                      R"("albumName":"First Album","duration":180,"instrumental":false,)"
                      R"("plainLyrics":"First line\nSecond line",)"
                      R"("syncedLyrics":"[00:01.00]First line\n[00:05.00]Second line"})");

const QByteArray kSearchHit = QByteArrayLiteral("[") + kOneTrack + QByteArrayLiteral("]");

// The same song written down by somebody who gave no times.
const QByteArray kUntimedTrack =
    QByteArrayLiteral(R"({"trackName":"First Song","artistName":"First Artist",)"
                      R"("albumName":"First Album","duration":180,"instrumental":false,)"
                      R"("plainLyrics":"First line\nSecond line","syncedLyrics":null})");

// And a longer recording of it, which is timed.
const QByteArray kLongerTrack =
    QByteArrayLiteral(R"({"trackName":"First Song","artistName":"First Artist",)"
                      R"("albumName":"Second Album","duration":240,"instrumental":false,)"
                      R"("plainLyrics":"Third line","syncedLyrics":"[00:09.00]Third line"})");

[[nodiscard]] lw::core::TrackInfo aTrack() {
    lw::core::TrackInfo track;
    track.title = QStringLiteral("First Song");
    track.artist = QStringLiteral("First Artist");
    track.album = QStringLiteral("First Album");
    track.durationMs = 180000;
    track.sourceApp = QStringLiteral("Placeholder Player");
    return track;
}

[[nodiscard]] int asked(const QStringList& targets, const QString& path) {
    int count = 0;
    for (const QString& target : targets) {
        if (target.startsWith(path)) {
            ++count;
        }
    }
    return count;
}

}  // namespace

class TestLrclibClient : public QObject {
    Q_OBJECT

private slots:
    void init();

    void findsLyricsFromAnExactMatch();
    void fallsBackToSearchWhenThereIsNoExactMatch();
    void searchesOnWhereTheExactMatchHasNoTimes();
    void keepsTheExactMatchWhereNothingBetterIsFound_data();
    void keepsTheExactMatchWhereNothingBetterIsFound();

    void triesAgainWhenTheServiceIsUnavailable();
    void triesAgainWhenTheSearchIsUnavailable();
    void givesUpAfterOneRetry();
    void treatsARejectedQueryAsAnAnswerRatherThanAnOutage();
    void doesNotTakeBeingToldToWaitForAnAnswer();
    void saysWhatWentWrongRatherThanJustThatItDid();

    void givesTheSearchItsOwnTimeRatherThanWhatIsLeft();

    void throwsAwayTheAnswerToACancelledLookup();

private:
    std::unique_ptr<FakeService> m_service;
    std::unique_ptr<LrclibClient> m_client;
};

void TestLrclibClient::init() {
    m_service = std::make_unique<FakeService>();
    QVERIFY(m_service->listen(QHostAddress::LocalHost));

    m_client = std::make_unique<LrclibClient>(m_service->baseUrl(), nullptr);
}

void TestLrclibClient::findsLyricsFromAnExactMatch() {
    m_service->willAnswer({200, kOneTrack, 0});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    m_client->request(1, aTrack());
    QTRY_COMPARE(ready.count(), 1);

    const auto result = ready.at(0).at(1).value<lw::core::LyricsResult>();
    QVERIFY(result.found());
    QCOMPARE(result.document.lines().size(), 2);

    // Nothing to search for once the exact match answered.
    QCOMPARE(asked(m_service->targets(), QStringLiteral("/api/get")), 1);
    QCOMPARE(asked(m_service->targets(), QStringLiteral("/api/search")), 0);
}

void TestLrclibClient::fallsBackToSearchWhenThereIsNoExactMatch() {
    m_service->willAnswer({404, QByteArrayLiteral("{}"), 0});
    m_service->willAnswer({200, kSearchHit, 0});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    m_client->request(1, aTrack());
    QTRY_COMPARE(ready.count(), 1);

    QVERIFY(ready.at(0).at(1).value<lw::core::LyricsResult>().found());
    QCOMPARE(asked(m_service->targets(), QStringLiteral("/api/search")), 1);
}

void TestLrclibClient::searchesOnWhereTheExactMatchHasNoTimes() {
    m_service->willAnswer({200, kUntimedTrack, 0});
    m_service->willAnswer({200, "[" + kLongerTrack + "," + kOneTrack + "]", 0});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    // The length unknown, which must not let the longer recording in.
    lw::core::TrackInfo track = aTrack();
    track.durationMs = 0;
    m_client->request(1, track);
    QTRY_COMPARE(ready.count(), 1);

    const auto result = ready.at(0).at(1).value<lw::core::LyricsResult>();
    QCOMPARE(result.kind(), lw::core::LyricsKind::Synced);
    QCOMPARE(result.document.lines().size(), 2);
    QVERIFY(!result.durationMismatch);
}

void TestLrclibClient::keepsTheExactMatchWhereNothingBetterIsFound_data() {
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("found");

    QTest::newRow("nothing") << 200 << QByteArrayLiteral("[]");
    QTest::newRow("not known") << 404 << QByteArrayLiteral("{}");
    QTest::newRow("only another recording") << 200 << QByteArray("[" + kLongerTrack + "]");
    QTest::newRow("out of order") << 503 << QByteArrayLiteral("busy");
}

void TestLrclibClient::keepsTheExactMatchWhereNothingBetterIsFound() {
    QFETCH(int, status);
    QFETCH(QByteArray, found);
    m_service->willAnswer({200, kUntimedTrack, 0});
    m_service->willAnswer({status, found, 0});
    m_service->willAnswer({status, found, 0});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_client.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_client->request(1, aTrack());
    QTRY_COMPARE(ready.count(), 1);

    const auto result = ready.at(0).at(1).value<lw::core::LyricsResult>();
    QCOMPARE(result.kind(), lw::core::LyricsKind::Plain);
    QVERIFY(result.document.plainText().startsWith(QStringLiteral("First line")));
    QCOMPARE(failed.count(), 0);
}

void TestLrclibClient::triesAgainWhenTheServiceIsUnavailable() {
    // The service answers 503 under load often enough that giving up on the
    // first one loses lyrics that are there.
    m_service->willAnswer({503, QByteArrayLiteral("busy"), 0});
    m_service->willAnswer({200, kOneTrack, 0});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_client.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_client->request(1, aTrack());
    QTRY_COMPARE(ready.count(), 1);

    QVERIFY(ready.at(0).at(1).value<lw::core::LyricsResult>().found());
    QCOMPARE(failed.count(), 0);
    QCOMPARE(asked(m_service->targets(), QStringLiteral("/api/get")), 2);
}

void TestLrclibClient::triesAgainWhenTheSearchIsUnavailable() {
    m_service->willAnswer({404, QByteArrayLiteral("{}"), 0});
    m_service->willAnswer({503, QByteArrayLiteral("busy"), 0});
    m_service->willAnswer({200, kSearchHit, 0});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    m_client->request(1, aTrack());
    QTRY_COMPARE(ready.count(), 1);

    QVERIFY(ready.at(0).at(1).value<lw::core::LyricsResult>().found());

    // The retry is the same search again, not the next step, and not a
    // report that nothing was found.
    QCOMPARE(asked(m_service->targets(), QStringLiteral("/api/search")), 2);
}

void TestLrclibClient::givesUpAfterOneRetry() {
    m_service->willAnswer({503, QByteArrayLiteral("busy"), 0});
    m_service->willAnswer({503, QByteArrayLiteral("still busy"), 0});

    QSignalSpy failed(m_client.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(failed.isValid());

    m_client->request(1, aTrack());
    QTRY_COMPARE(failed.count(), 1);

    // A failure, not "this song has no lyrics": that difference is what
    // stops an outage being recorded as a verdict.
    const auto status = failed.at(0).at(1).value<lw::core::StatusEvent>();
    QCOMPARE(status.kind, lw::core::StatusKind::NetworkUnavailable);
    QCOMPARE(asked(m_service->targets(), QStringLiteral("/api/get")), 2);
}

void TestLrclibClient::treatsARejectedQueryAsAnAnswerRatherThanAnOutage() {
    // 404 is the service saying it has nothing, so retrying would only ask
    // the same question twice.
    m_service->willAnswer({404, QByteArrayLiteral("{}"), 0});
    m_service->willAnswer({404, QByteArrayLiteral("[]"), 0});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QVERIFY(ready.isValid());

    m_client->request(1, aTrack());
    QTRY_COMPARE(ready.count(), 1);

    QVERIFY(!ready.at(0).at(1).value<lw::core::LyricsResult>().found());
    QCOMPARE(m_service->targets().size(), 2);
}

void TestLrclibClient::doesNotTakeBeingToldToWaitForAnAnswer() {
    // Taken for one, it would be remembered for a week that the song has no
    // lyrics.
    m_service->willAnswer({429, QByteArrayLiteral("too many"), 0});
    m_service->willAnswer({429, QByteArrayLiteral("too many"), 0});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_client.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_client->request(1, aTrack());
    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(ready.count(), 0);
}

void TestLrclibClient::saysWhatWentWrongRatherThanJustThatItDid() {
    m_service->willAnswer({503, QByteArrayLiteral("busy"), 0});
    m_service->willAnswer({503, QByteArrayLiteral("busy"), 0});

    QSignalSpy failed(m_client.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(failed.isValid());

    m_client->request(1, aTrack());
    QTRY_COMPARE(failed.count(), 1);

    // Qt's own message for this ends in "server replied: " with nothing
    // after it, because HTTP/2 carries no reason phrase. Without the status
    // the report says only that something went wrong.
    const auto status = failed.at(0).at(1).value<lw::core::StatusEvent>();
    QVERIFY2(status.detail.contains(QStringLiteral("503")), qPrintable(status.detail));
}

void TestLrclibClient::givesTheSearchItsOwnTimeRatherThanWhatIsLeft() {
    // Deliberately slow, because the budget is the thing under test. The
    // exact lookup spends most of it and the search then needs more than
    // what is left, which is the ordinary shape of a lookup while the
    // service is busy.
    const int exactMs = LrclibClient::kTimeoutMs - 600;
    const int searchMs = 1200;

    m_service->willAnswer({404, QByteArrayLiteral("{}"), exactMs});
    m_service->willAnswer({200, kSearchHit, searchMs});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_client.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_client->request(1, aTrack());

    QTRY_VERIFY_WITH_TIMEOUT(ready.count() == 1, exactMs + searchMs + 2000);
    QVERIFY(ready.at(0).at(1).value<lw::core::LyricsResult>().found());
    QCOMPARE(failed.count(), 0);
}

void TestLrclibClient::throwsAwayTheAnswerToACancelledLookup() {
    m_service->willAnswer({200, kOneTrack, 400});

    QSignalSpy ready(m_client.get(), &lw::core::ILyricsProvider::resultReady);
    QSignalSpy failed(m_client.get(), &lw::core::ILyricsProvider::requestFailed);
    QVERIFY(ready.isValid());
    QVERIFY(failed.isValid());

    m_client->request(1, aTrack());
    m_client->cancel(1);

    // An aborted reply still finishes, so the answer has to be thrown away
    // rather than merely left unused.
    QTest::qWait(1200);
    QCOMPARE(ready.count(), 0);
    QCOMPARE(failed.count(), 0);
}

QTEST_MAIN(TestLrclibClient)

#include "tst_lrclib_client.moc"
