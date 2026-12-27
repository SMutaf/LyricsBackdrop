#include "app/update_check.h"

#include <QByteArray>
#include <QHostAddress>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QUrl>

using lw::app::UpdateCheck;

namespace {

// A stand-in for GitHub, which says the same thing to whoever asks.
class FakeReleases final : public QTcpServer {
public:
    FakeReleases(int status, QByteArray body) : m_status(status), m_body(std::move(body)) {
        connect(this, &QTcpServer::newConnection, this, [this] {
            QTcpSocket* socket = nextPendingConnection();
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
                m_asked += socket->readAll();
                if (!m_asked.contains("\r\n\r\n")) {
                    return;
                }
                socket->write("HTTP/1.1 " + QByteArray::number(m_status) + " Scripted\r\n" +
                              "Content-Length: " + QByteArray::number(m_body.size()) +
                              "\r\nConnection: close\r\n\r\n" + m_body);
                socket->disconnectFromHost();
                ++m_answers;
            });
        });
    }

    [[nodiscard]] QUrl address() const {
        return QUrl(QStringLiteral("http://127.0.0.1:%1/latest").arg(serverPort()));
    }
    [[nodiscard]] QByteArray asked() const {
        return m_asked;
    }
    [[nodiscard]] int answers() const {
        return m_answers;
    }

private:
    int m_status;
    QByteArray m_body;
    QByteArray m_asked;
    int m_answers = 0;
};

QByteArray release(const QByteArray& tag, const QByteArray& page) {
    return R"({"tag_name":")" + tag + R"(","html_url":")" + page + R"("})";
}

}  // namespace

class TestUpdateCheck : public QObject {
    Q_OBJECT

private slots:
    void saysOnlyWhatIsNewer_data();
    void saysOnlyWhatIsNewer();
    void saysNothingOfItselfButItsVersion();
    void goesNowhereButToItsOwnPages();
    void asksOnlyWhereItIsWanted();
};

void TestUpdateCheck::saysOnlyWhatIsNewer_data() {
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("found");

    const QByteArray page = "https://github.com/SMutaf/LyricsBackdrop/releases/tag/x";
    QTest::newRow("newer") << 200 << release("v1.10.0", page) << QStringLiteral("1.10.0");
    QTest::newRow("newer, without the letter") << 200 << release("1.9.1", page)
                                               << QStringLiteral("1.9.1");
    QTest::newRow("the same") << 200 << release("v1.9.0", page) << QString{};
    QTest::newRow("older") << 200 << release("v1.8.7", page) << QString{};
    QTest::newRow("not a version") << 200 << release("nightly", page) << QString{};
    QTest::newRow("not an answer") << 200 << QByteArray("<html>") << QString{};
    QTest::newRow("no release yet") << 404 << QByteArray(R"({"message":"Not Found"})") << QString{};
}

void TestUpdateCheck::saysOnlyWhatIsNewer() {
    QFETCH(int, status);
    QFETCH(QByteArray, body);
    QFETCH(QString, found);

    FakeReleases releases(status, body);
    QVERIFY(releases.listen(QHostAddress::LocalHost));
    UpdateCheck check(releases.address(), QStringLiteral("1.9.0"));
    QSignalSpy spy(&check, &UpdateCheck::newVersionFound);

    check.ask();
    QTRY_COMPARE(releases.answers(), 1);
    if (found.isEmpty()) {
        QVERIFY(!spy.wait(200));
    } else {
        QTRY_COMPARE(spy.count(), 1);
        QCOMPARE(spy.first().first().toString(), found);

        // Told once, however often it is asked.
        check.ask();
        QTRY_COMPARE(releases.answers(), 2);
        QVERIFY(!spy.wait(200));
    }
    QCOMPARE(check.newVersion(), found);
}

void TestUpdateCheck::saysNothingOfItselfButItsVersion() {
    FakeReleases releases(200, release("v1.0.0", "x"));
    QVERIFY(releases.listen(QHostAddress::LocalHost));
    UpdateCheck check(releases.address(), QStringLiteral("1.9.0"));

    check.ask();
    QTRY_COMPARE(releases.answers(), 1);
    QVERIFY(releases.asked().startsWith("GET /latest HTTP/1.1"));
    QVERIFY(releases.asked().contains("LyricsBackdrop/1.9.0"));
    QVERIFY(!releases.asked().toLower().contains("cookie"));
}

void TestUpdateCheck::goesNowhereButToItsOwnPages() {
    const QString home = QStringLiteral("https://github.com/SMutaf/LyricsBackdrop/");
    const auto pageAfter = [](const QByteArray& page) {
        FakeReleases releases(200, release("v2.0.0", page));
        if (!releases.listen(QHostAddress::LocalHost)) {
            return QUrl{};
        }
        UpdateCheck check(releases.address(), QStringLiteral("1.9.0"));
        QSignalSpy spy(&check, &UpdateCheck::newVersionFound);
        check.ask();
        return spy.wait(3000) ? check.page() : QUrl{};
    };

    const QByteArray ours = "https://github.com/SMutaf/LyricsBackdrop/releases/tag/v2.0.0";
    QCOMPARE(pageAfter(ours), QUrl(QString::fromUtf8(ours)));
    QCOMPARE(pageAfter("https://example.com/setup.exe"), QUrl(home + QStringLiteral("releases/latest")));
    QCOMPARE(pageAfter("https://github.com/SMutaf/LyricsBackdropX/releases"),
             QUrl(home + QStringLiteral("releases/latest")));
}

void TestUpdateCheck::asksOnlyWhereItIsWanted() {
    UpdateCheck check(QUrl(QStringLiteral("http://127.0.0.1:1/")), QStringLiteral("1.9.0"));
    QVERIFY(!check.isEnabled());
    check.setEnabled(true);
    QVERIFY(check.isEnabled());
    check.setEnabled(false);
    QVERIFY(!check.isEnabled());
}

QTEST_GUILESS_MAIN(TestUpdateCheck)
#include "tst_update_check.moc"
