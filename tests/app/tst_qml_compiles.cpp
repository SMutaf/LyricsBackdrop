#include "view/qml_types.h"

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

    // The lyrics, which are the same files the wallpaper plugin loads.
    QTest::newRow("lyrics view") << QStringLiteral("qrc:/lw/view/LyricsView.qml");
    QTest::newRow("lyrics line") << QStringLiteral("qrc:/lw/view/LyricsLine.qml");
    QTest::newRow("status overlay") << QStringLiteral("qrc:/lw/view/StatusOverlay.qml");
    QTest::newRow("scene elements") << QStringLiteral("qrc:/lw/view/SceneElements.qml");

    // The windows, which a user may not open for weeks.
    QTest::newRow("search window") << QStringLiteral("qrc:/lw/app/ManualSearchWindow.qml");

    // The style editor, and every piece it is built out of. These are drawn
    // rather than taken from a control set, so there is nobody else to catch
    // a typo in one of them.
    QTest::newRow("window") << QStringLiteral("qrc:/lw/app/MainWindow.qml");
    QTest::newRow("welcome") << QStringLiteral("qrc:/lw/app/WelcomeOverlay.qml");
    QTest::newRow("settings pane") << QStringLiteral("qrc:/lw/app/SettingsPane.qml");
    QTest::newRow("settings heading") << QStringLiteral("qrc:/lw/app/SettingsHeading.qml");
    QTest::newRow("settings note") << QStringLiteral("qrc:/lw/app/SettingsNote.qml");
    QTest::newRow("settings switch") << QStringLiteral("qrc:/lw/app/SettingsSwitch.qml");
    QTest::newRow("editor palette") << QStringLiteral("qrc:/lw/app/EditorPalette.qml");
    QTest::newRow("editor button") << QStringLiteral("qrc:/lw/app/EditorButton.qml");
    QTest::newRow("editor slider") << QStringLiteral("qrc:/lw/app/EditorSlider.qml");
    QTest::newRow("editor toggle") << QStringLiteral("qrc:/lw/app/EditorToggle.qml");
    QTest::newRow("editor choice") << QStringLiteral("qrc:/lw/app/EditorChoice.qml");
    QTest::newRow("editor anchor grid") << QStringLiteral("qrc:/lw/app/EditorAnchorGrid.qml");
    QTest::newRow("editor alignment") << QStringLiteral("qrc:/lw/app/EditorAlignment.qml");
    QTest::newRow("editor font field") << QStringLiteral("qrc:/lw/app/EditorFontField.qml");
    QTest::newRow("editor colour field") << QStringLiteral("qrc:/lw/app/EditorColorField.qml");
    QTest::newRow("editor text field") << QStringLiteral("qrc:/lw/app/EditorTextField.qml");
    QTest::newRow("editor property row") << QStringLiteral("qrc:/lw/app/EditorPropertyRow.qml");
    QTest::newRow("editor property panel") << QStringLiteral("qrc:/lw/app/EditorPropertyPanel.qml");
    QTest::newRow("editor category row") << QStringLiteral("qrc:/lw/app/EditorCategoryRow.qml");
    QTest::newRow("editor sidebar") << QStringLiteral("qrc:/lw/app/EditorSidebar.qml");
    QTest::newRow("editor sidebar heading")
        << QStringLiteral("qrc:/lw/app/EditorSidebarHeading.qml");
    QTest::newRow("editor theme card") << QStringLiteral("qrc:/lw/app/EditorThemeCard.qml");
    QTest::newRow("editor theme panel") << QStringLiteral("qrc:/lw/app/EditorThemePanel.qml");
    QTest::newRow("editor preview pane") << QStringLiteral("qrc:/lw/app/EditorPreviewPane.qml");
    QTest::newRow("preview icons") << QStringLiteral("qrc:/lw/app/PreviewIcons.qml");
    QTest::newRow("preview box handles") << QStringLiteral("qrc:/lw/app/PreviewBoxHandles.qml");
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
