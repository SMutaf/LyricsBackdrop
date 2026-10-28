#include "view/qml_types.h"

#include <QDir>
#include <QDirIterator>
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
    void initTestCase();

    void everyShippedFileCompiles_data();
    void everyShippedFileCompiles();

    void theResourcesAreActuallyThere();
};

void TestQmlCompiles::initTestCase() {
    // The view's own type, which its QML mentions. Every engine that loads
    // that QML registers it; this one compiles the files without building
    // a view, so it says so itself.
    lw::view::registerQmlTypes();
}

void TestQmlCompiles::everyShippedFileCompiles_data() {
    QTest::addColumn<QString>("url");

    // Found rather than listed: every QML file in the resources is compiled,
    // so a file added to a window, to the view or to the lyric styles is
    // covered by being shipped rather than by somebody remembering to add a
    // row here.
    QDirIterator files(QStringLiteral(":/lw"),
                       {QStringLiteral("*.qml")},
                       QDir::Files,
                       QDirIterator::Subdirectories);

    QStringList found;
    while (files.hasNext()) {
        found.append(files.next());
    }

    found.sort();

    // A test that finds nothing passes, which would be the worst kind of
    // green: the resources are built into this binary, so they are there.
    QVERIFY2(found.size() > 20, qPrintable(QString::number(found.size())));

    for (const QString& path : found) {
        // ":/lw/view/LyricsView.qml" reads as "view/LyricsView".
        const QString name =
            path.mid(QStringLiteral(":/lw/").size(),
                     path.size() - QStringLiteral(":/lw/").size() - QStringLiteral(".qml").size());

        QTest::newRow(qPrintable(name)) << QStringLiteral("qrc") + path;
    }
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
