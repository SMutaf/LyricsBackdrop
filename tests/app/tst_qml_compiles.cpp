#include <QGuiApplication>
#include <QObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QUrl>

// Every QML file the application ships, compiled.
//
// QML is not checked by the compiler, so a misspelled property or an import
// that is not installed is found when a window is opened rather than when the
// project is built. Most of these windows are opened rarely: the settings
// when something is wrong, the search when lyrics are missing. A typo in one
// of those could survive a long time.
//
// Compiling is not running. It will not catch a binding that reads a property
// nothing provides, because that is a runtime question. It does catch
// everything that is a question about the file itself: syntax, unknown types,
// and imports that are not there.
class TestQmlCompiles : public QObject {
    Q_OBJECT

private slots:
    void everyShippedFileCompiles_data();
    void everyShippedFileCompiles();

    void theResourcesAreActuallyThere();
};

void TestQmlCompiles::everyShippedFileCompiles_data() {
    QTest::addColumn<QString>("url");

    // The lyrics, which are the same files the wallpaper plugin loads.
    QTest::newRow("lyrics view") << QStringLiteral("qrc:/lw/view/LyricsView.qml");
    QTest::newRow("lyrics line") << QStringLiteral("qrc:/lw/view/LyricsLine.qml");
    QTest::newRow("status overlay") << QStringLiteral("qrc:/lw/view/StatusOverlay.qml");

    // The windows, which a user may not open for weeks.
    QTest::newRow("settings window") << QStringLiteral("qrc:/lw/app/SettingsWindow.qml");
    QTest::newRow("search window") << QStringLiteral("qrc:/lw/app/ManualSearchWindow.qml");
}

void TestQmlCompiles::everyShippedFileCompiles() {
    QFETCH(QString, url);

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(url));

    // Loading waits for a local file, so there is nothing to wait on here.
    QVERIFY2(!component.isError(), qPrintable(component.errorString()));
    QVERIFY(component.isReady());
}

void TestQmlCompiles::theResourcesAreActuallyThere() {
    // A file that is not in the resources compiles as nothing at all, so the
    // test above would pass for a file nobody shipped.
    QQmlEngine engine;
    QQmlComponent missing(&engine, QUrl(QStringLiteral("qrc:/lw/app/NoSuchWindow.qml")));

    QVERIFY(missing.isError());
}

QTEST_MAIN(TestQmlCompiles)

#include "tst_qml_compiles.moc"
