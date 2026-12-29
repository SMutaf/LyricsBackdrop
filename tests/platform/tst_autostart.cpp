#include "platform/i_autostart.h"

#include <QDir>
#include <QFile>
#include <QObject>
#include <QString>
#include <QTest>

#ifdef Q_OS_WIN
#include <QSettings>
#else
#include <QTemporaryDir>
#endif

#include <memory>

// Starting with the user's session, written somewhere that is not the user's
// session.
//
// The real entry is the one their machine acts on at every login, so the
// tests below never touch it. They point the same adapter at a throwaway
// location and clean it up afterwards.
class TestAutostart : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void startsTurnedOff();
    void turnsOnAndOffAgain();
    void turningOffWhatIsAlreadyOffIsHarmless();
    void startsWithoutItsWindow();
    void saysWhereTheEntryLives();

    void leavesTheRealEntryAlone();

private:
    [[nodiscard]] std::unique_ptr<lw::platform::IAutostart> underTest() const;
    void removeTheThrowawayLocation() const;

    QString m_location;

#ifndef Q_OS_WIN
    QTemporaryDir m_directory;
#endif
};

void TestAutostart::initTestCase() {
#ifdef Q_OS_WIN
    // Under the application's own key rather than Run, so that nothing here
    // can be mistaken for something to launch.
    m_location = QStringLiteral(R"(HKEY_CURRENT_USER\Software\LyricsBackdrop\test-autostart)");
#else
    QVERIFY(m_directory.isValid());
    m_location = QDir(m_directory.path()).filePath(QStringLiteral("autostart"));
#endif
}

void TestAutostart::init() {
    removeTheThrowawayLocation();
}

void TestAutostart::cleanup() {
    removeTheThrowawayLocation();
}

std::unique_ptr<lw::platform::IAutostart> TestAutostart::underTest() const {
    return lw::platform::createAutostartIn(m_location);
}

void TestAutostart::removeTheThrowawayLocation() const {
#ifdef Q_OS_WIN
    QSettings scratch(m_location, QSettings::NativeFormat);
    scratch.clear();
    scratch.sync();
#else
    QDir(m_location).removeRecursively();
#endif
}

void TestAutostart::startsTurnedOff() {
    QVERIFY(!underTest()->isEnabled());
}

void TestAutostart::turnsOnAndOffAgain() {
    const std::unique_ptr<lw::platform::IAutostart> autostart = underTest();

    QVERIFY(autostart->setEnabled(true));
    QVERIFY(autostart->isEnabled());

    // Read through a second adapter, because what matters is what the system
    // will find at login, not what this object remembers.
    QVERIFY(underTest()->isEnabled());

    QVERIFY(autostart->setEnabled(false));
    QVERIFY(!autostart->isEnabled());
    QVERIFY(!underTest()->isEnabled());
}

void TestAutostart::turningOffWhatIsAlreadyOffIsHarmless() {
    const std::unique_ptr<lw::platform::IAutostart> autostart = underTest();

    QVERIFY(autostart->setEnabled(false));
    QVERIFY(!autostart->isEnabled());
}

void TestAutostart::startsWithoutItsWindow() {
    // Started by hand the application opens its window, so the entry has to
    // say that this is not by hand.
    QVERIFY(underTest()->setEnabled(true));

#ifdef Q_OS_WIN
    const QSettings scratch(m_location, QSettings::NativeFormat);
    const QString command = scratch.value(QStringLiteral("LyricsBackdrop")).toString();
    QVERIFY2(command.startsWith(QLatin1Char('"')), qPrintable(command));
    QVERIFY2(command.endsWith(QStringLiteral("\" --background")), qPrintable(command));
#else
    QFile entry(QDir(m_location).filePath(QStringLiteral("lyricsbackdrop.desktop")));
    QVERIFY(entry.open(QIODevice::ReadOnly));
    QVERIFY(entry.readAll().contains(" --background\n"));
#endif
}

void TestAutostart::saysWhereTheEntryLives() {
    // Shown in the settings, and the first thing worth knowing when turning
    // it on does not take effect.
    const QString description = underTest()->describe();

    QVERIFY(!description.isEmpty());
    QVERIFY2(description.contains(m_location), qPrintable(description));
}

void TestAutostart::leavesTheRealEntryAlone() {
    const std::unique_ptr<lw::platform::IAutostart> real = lw::platform::createAutostart();
    const bool before = real->isEnabled();

    const std::unique_ptr<lw::platform::IAutostart> autostart = underTest();
    QVERIFY(autostart->setEnabled(true));
    QVERIFY(autostart->setEnabled(false));

    // The point of the whole seam: whatever the tests above do, the entry
    // the machine acts on at login is untouched.
    QCOMPARE(real->isEnabled(), before);
    QVERIFY(real->describe() != autostart->describe());
}

QTEST_MAIN(TestAutostart)

#include "tst_autostart.moc"
