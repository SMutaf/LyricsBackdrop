#include "app/logging.h"
#include "app/single_instance.h"
#include "core/account_name.h"
#include "platform/i_autostart.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <QUuid>

#include <atomic>
#include <memory>

using lw::app::Logging;
using lw::app::SingleInstance;

namespace {

QString uniqueName() {
    return QStringLiteral("lw-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(12);
}

bool writeOfSize(const QString& path, qint64 bytes) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    return file.write(QByteArray(static_cast<qsizetype>(bytes), 'x')) == bytes;
}

}  // namespace

class TestAppServices : public QObject {
    Q_OBJECT

private slots:
    void init();

    void oneCopyClaimsTheName();
    void aSecondCopyIsTurnedAway();
    void aSecondCopyWakesTheFirst();
    void nothingAnswersWhenNobodyIsRunning();
    void theInstallerCanAskItToGo();
    void takesOverANameLeftBehindByACrash();
    void leavesTheNextAccountItsOwnCopy();

    void writesToALogFile();
    void rotatesWhenTheLogIsFull();
    void keepsOnlyAsManyOldLogsAsItSaid();
    void rotatingWithNoLogIsHarmless();

    void readsTheLoginEntry();
    void describesWhereTheLoginEntryLives();

private:
    QTemporaryDir m_directory;
};

void TestAppServices::init() {
    QVERIFY(m_directory.isValid());
}

void TestAppServices::oneCopyClaimsTheName() {
    SingleInstance instance;
    const QString name = uniqueName();

    QVERIFY(instance.claim(name));
    QVERIFY(instance.isPrimary());
    QCOMPARE(instance.name(), name);
}

void TestAppServices::aSecondCopyIsTurnedAway() {
    const QString name = uniqueName();

    SingleInstance first;
    QVERIFY(first.claim(name));

    SingleInstance second;
    QVERIFY(!second.claim(name));
    QVERIFY(!second.isPrimary());
}

void TestAppServices::aSecondCopyWakesTheFirst() {
    const QString name = uniqueName();

    SingleInstance first;
    QVERIFY(first.claim(name));

    QSignalSpy spy(&first, &SingleInstance::secondInstanceStarted);
    QVERIFY(spy.isValid());

    SingleInstance second;
    QVERIFY(!second.claim(name));

    // Starting it again should open the settings of the copy that is
    // running, which is what makes a launcher icon do something useful.
    QVERIFY(spy.wait(2000));
    QCOMPARE(spy.count(), 1);
}

void TestAppServices::nothingAnswersWhenNobodyIsRunning() {
    QVERIFY(!SingleInstance::notifyRunningInstance(uniqueName(), 200));
}

void TestAppServices::theInstallerCanAskItToGo() {
    const QString name = uniqueName();

    // With nobody there, there is nothing to wait for.
    QVERIFY(SingleInstance::askToQuit(name));

    auto running = std::make_unique<SingleInstance>();
    QVERIFY(running->claim(name));
    const QSignalSpy started(running.get(), &SingleInstance::secondInstanceStarted);
    const QSignalSpy asked(running.get(), &SingleInstance::quitRequested);

    // From another thread, as the installer's copy is another process: it
    // waits, and the one that is running has to go on in the meantime.
    std::atomic<bool> gone = false;
    const std::unique_ptr<QThread> installer(
        QThread::create([&gone, name] { gone = SingleInstance::askToQuit(name); }));
    installer->start();

    QTRY_COMPARE(asked.count(), 1);
    QCOMPARE(started.count(), 0);
    QVERIFY(!gone);

    running.reset();
    QVERIFY(installer->wait(5000));
    QVERIFY(gone);
}

void TestAppServices::takesOverANameLeftBehindByACrash() {
    const QString name = uniqueName();

    {
        SingleInstance crashed;
        QVERIFY(crashed.claim(name));
    }

    // A copy that was killed may leave the name behind. Asking is the only
    // way to tell a leftover apart from a copy that is really running.
    SingleInstance fresh;
    QVERIFY(fresh.claim(name));
    QVERIFY(fresh.isPrimary());
}

// The name is the whole computer's. One for everybody would have a copy left
// running in one account keep it from starting in the next.
void TestAppServices::leavesTheNextAccountItsOwnCopy() {
    using lw::core::accountName;
    const QString name = QStringLiteral("lw-test");
    const QString one = accountName(name, QStringLiteral("C:/Users/one"));
    const QString another = accountName(name, QStringLiteral("C:/Users/another"));

    QVERIFY(one != another);
    QCOMPARE(accountName(name, QStringLiteral("C:/Users/one")), one);
    QVERIFY(one.startsWith(name));
    QVERIFY(!one.contains(QStringLiteral("one")));

    QCOMPARE(SingleInstance::defaultName(), accountName(QStringLiteral("lyricsbackdrop-instance")));
}

void TestAppServices::writesToALogFile() {
    const QString path = QDir(m_directory.path()).filePath(QStringLiteral("test.log"));

    QVERIFY(Logging::start(path));
    QCOMPARE(Logging::currentPath(), path);

    qWarning("a placeholder message");
    Logging::stop();

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray contents = file.readAll();

    // An application that runs all day is one whose problems are reported
    // hours later by someone who was not watching a console.
    QVERIFY(contents.contains("a placeholder message"));
    QVERIFY(contents.contains("warn"));
}

void TestAppServices::rotatesWhenTheLogIsFull() {
    const QString path = QDir(m_directory.path()).filePath(QStringLiteral("rotate.log"));
    QVERIFY(writeOfSize(path, 1024));

    Logging::rotate(path);

    QVERIFY(!QFileInfo::exists(path));
    QVERIFY(QFileInfo::exists(path + QStringLiteral(".1")));
    QCOMPARE(QFileInfo(path + QStringLiteral(".1")).size(), 1024);
}

void TestAppServices::keepsOnlyAsManyOldLogsAsItSaid() {
    const QString path = QDir(m_directory.path()).filePath(QStringLiteral("many.log"));

    // Rotated more times than it keeps, so the oldest must fall off the end
    // rather than the file growing without limit on a machine it never
    // leaves.
    for (int round = 0; round < Logging::kKeptFiles + 4; ++round) {
        QVERIFY(writeOfSize(path, 32));
        Logging::rotate(path);
    }

    QVERIFY(QFileInfo::exists(path + QStringLiteral(".1")));
    QVERIFY(QFileInfo::exists(path + QStringLiteral(".%1").arg(Logging::kKeptFiles)));
    QVERIFY(!QFileInfo::exists(path + QStringLiteral(".%1").arg(Logging::kKeptFiles + 1)));
}

void TestAppServices::rotatingWithNoLogIsHarmless() {
    Logging::rotate(QDir(m_directory.path()).filePath(QStringLiteral("absent.log")));
    Logging::rotate(QString{});
    QVERIFY(true);
}

void TestAppServices::readsTheLoginEntry() {
    const std::unique_ptr<lw::platform::IAutostart> autostart = lw::platform::createAutostart();
    QVERIFY(autostart != nullptr);

    // Read only, deliberately. Turning the real entry on here would write
    // this test's own path into it, and turning it off again would not undo
    // that for anyone who had it on: their login would point at a test
    // binary. What writing does is covered against a throwaway location in
    // tst_autostart.
    const bool enabled = autostart->isEnabled();
    QCOMPARE(autostart->isEnabled(), enabled);
}

void TestAppServices::describesWhereTheLoginEntryLives() {
    const std::unique_ptr<lw::platform::IAutostart> autostart = lw::platform::createAutostart();
    QVERIFY(autostart != nullptr);

    // Shown in the settings, and the first thing worth knowing when it does
    // not take effect.
    QVERIFY(!autostart->describe().isEmpty());
}

QTEST_GUILESS_MAIN(TestAppServices)

#include "tst_app_services.moc"
