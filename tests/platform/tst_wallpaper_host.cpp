#include "platform/i_wallpaper_host.h"
#include "platform/wallpaper_host_factory.h"
#include "platform/windows/desktop_hierarchy.h"
#include "platform/windows/fullscreen_watcher.h"
#include "platform/windows/windows_shell_watcher.h"
#include "platform/windows/windows_wallpaper_reader.h"

#include <QGuiApplication>
#include <QObject>
#include <QRect>
#include <QScreen>
#include <QSignalSpy>
#include <QTest>
#include <QWindow>

#include <memory>
#include <windows.h>

using namespace lw;

// Whether a machine has two monitors, a picture for a wallpaper or a game
// running is not something a test can arrange, so nothing here asserts what
// was found. What it does assert is that every one of these can be asked, on
// a real desktop, without crashing, hanging or leaving the shell changed, and
// that attaching and detaching are safe in every order. Those are the
// mistakes that would show up on a user's machine rather than here.
class TestWallpaperHost : public QObject {
    Q_OBJECT

private slots:
    void findsAKnownDesktopArrangement();
    void detectionIsRepeatable();
    void everyLayoutHasAName();
    void describesTheHierarchy();

    void readsTheBackground();
    void readingTheBackgroundIsRepeatable();

    void listensForShellMessages();
    void watchesForSomethingCoveringTheScreen();
    void judgesFullscreenAgainstTheGivenMonitor();
    void takesTheShellsOwnPanelsForNoGame();

    void factoryProducesAHost();
    void reportsDiagnosticsBeforeAttaching();
    void detachWithoutAttachIsHarmless();
    void attachingNothingFails();
    void survivesRepeatedAttachAndDetach();
};

void TestWallpaperHost::findsAKnownDesktopArrangement() {
    const platform::DesktopHost host = platform::findDesktopHost();

    // Running at all means there is a desktop, so one of the arrangements
    // should have matched. A failure here on a new Windows build is exactly
    // what this test is for.
    QVERIFY2(host.isValid(),
             qPrintable(QStringLiteral("the desktop was not recognised:\n%1")
                            .arg(platform::describeDesktopHierarchy())));
    QVERIFY(host.layout != platform::DesktopLayout::Unknown);
}

void TestWallpaperHost::detectionIsRepeatable() {
    const platform::DesktopHost first = platform::findDesktopHost();
    const platform::DesktopHost second = platform::findDesktopHost();

    // Recovering from an Explorer restart is asking again, so asking twice
    // has to be safe and has to give the same answer.
    QCOMPARE(second.layout, first.layout);
    QCOMPARE(second.host, first.host);
}

void TestWallpaperHost::everyLayoutHasAName() {
    for (const platform::DesktopLayout layout : {platform::DesktopLayout::Unknown,
                                                 platform::DesktopLayout::WorkerInsideProgman,
                                                 platform::DesktopLayout::SeparateWorkerWindow,
                                                 platform::DesktopLayout::ProgmanFallback}) {
        QVERIFY(!platform::describeLayout(layout).isEmpty());
    }
}

void TestWallpaperHost::describesTheHierarchy() {
    const QString description = platform::describeDesktopHierarchy();

    // This is what a user is asked to send when attaching goes wrong, so it
    // has to say something.
    QVERIFY(!description.isEmpty());
    QVERIFY(description.contains(QStringLiteral("Progman")));
}

void TestWallpaperHost::readsTheBackground() {
    const platform::DesktopBackground background = platform::readDesktopBackground();

    // A desktop set to a plain colour has no image, which is not a failure.
    QVERIFY(background.color.isValid());
    QVERIFY(!background.fitMode.isEmpty());
}

void TestWallpaperHost::readingTheBackgroundIsRepeatable() {
    const platform::DesktopBackground first = platform::readDesktopBackground();
    const platform::DesktopBackground second = platform::readDesktopBackground();

    QCOMPARE(second.imagePath, first.imagePath);
    QCOMPARE(second.color, first.color);
    QCOMPARE(second.fitMode, first.fitMode);
}

void TestWallpaperHost::listensForShellMessages() {
    const platform::WindowsShellWatcher watcher;

    // Without its own top level window none of the shell's broadcasts would
    // arrive, and an Explorer restart would leave the view gone for good.
    QVERIFY(watcher.isListening());
}

void TestWallpaperHost::watchesForSomethingCoveringTheScreen() {
    platform::FullscreenWatcher watcher;

    QSignalSpy spy(&watcher, &platform::FullscreenWatcher::desktopVisibleChanged);
    QVERIFY(spy.isValid());

    // Asking again must not invent a change.
    const bool before = watcher.isDesktopVisible();
    watcher.reevaluate();
    QCOMPARE(watcher.isDesktopVisible(), before);
    QCOMPARE(spy.count(), 0);
}

void TestWallpaperHost::judgesFullscreenAgainstTheGivenMonitor() {
    platform::FullscreenWatcher watcher;

    const QRect elsewhere(100000, 100000, 1920, 1080);
    watcher.setMonitorRect(elsewhere);
    QCOMPARE(watcher.monitorRect(), elsewhere);

    // Nothing can be covering a screen that is nowhere near anything, a
    // maximised window on another one included.
    QVERIFY(watcher.isDesktopVisible());
    watcher.setCountsMaximised(true);
    QVERIFY(watcher.isDesktopVisible());
    QVERIFY(!watcher.isScreenTaken());
}

void TestWallpaperHost::takesTheShellsOwnPanelsForNoGame() {
    using platform::FullscreenWatcher;
    const HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (taskbar == nullptr) {
        QSKIP("no shell is running here");
    }
    QVERIFY(FullscreenWatcher::isShellPanel(reinterpret_cast<quintptr>(taskbar)));

    // The one the choice between a program's windows is shown in, as large as
    // the display. It is there all along, hidden, on the Windows that has it.
    const HWND choice = FindWindowW(L"XamlExplorerHostIslandWindow", nullptr);
    if (choice != nullptr) {
        QVERIFY(FullscreenWatcher::isShellPanel(reinterpret_cast<quintptr>(choice)));
    }

    // A window of a program is not, not even one that keeps off the taskbar.
    QWindow window;
    window.setFlags(Qt::Tool | Qt::FramelessWindowHint);
    window.create();
    QVERIFY(!FullscreenWatcher::isShellPanel(window.winId()));
}

void TestWallpaperHost::factoryProducesAHost() {
    const std::unique_ptr<platform::IWallpaperHost> host = platform::createWallpaperHost();
    QVERIFY(host != nullptr);
}

void TestWallpaperHost::reportsDiagnosticsBeforeAttaching() {
    const std::unique_ptr<platform::IWallpaperHost> host = platform::createWallpaperHost();
    QVERIFY(host != nullptr);

    const QString diagnostics = host->diagnostics();
    QVERIFY(!diagnostics.isEmpty());
    QVERIFY(diagnostics.contains(QStringLiteral("desktop layout")));
    QVERIFY(!host->isAttached());

    // The primary screen is the default the brief asks for.
    if (const QScreen* primary = QGuiApplication::primaryScreen()) {
        QCOMPARE(host->targetGeometry(), primary->geometry());
    }
}

void TestWallpaperHost::detachWithoutAttachIsHarmless() {
    const std::unique_ptr<platform::IWallpaperHost> host = platform::createWallpaperHost();
    QVERIFY(host != nullptr);

    host->detach();
    host->detach();
    QVERIFY(!host->isAttached());
}

void TestWallpaperHost::attachingNothingFails() {
    const std::unique_ptr<platform::IWallpaperHost> host = platform::createWallpaperHost();
    QVERIFY(host != nullptr);

    QVERIFY(!host->attach(nullptr));
    QVERIFY(!host->isAttached());
}

void TestWallpaperHost::survivesRepeatedAttachAndDetach() {
    const std::unique_ptr<platform::IWallpaperHost> host = platform::createWallpaperHost();
    QVERIFY(host != nullptr);

    QWindow window;
    window.resize(64, 64);
    window.create();

    // Never shown, so nothing appears on anybody's desktop while the tests
    // run. Attaching a window that is not visible is also exactly what
    // happens when the application starts.
    for (int attempt = 0; attempt < 3; ++attempt) {
        // Whether it succeeds depends on the machine; that it is safe either
        // way does not.
        const bool attached = host->attach(&window);
        Q_UNUSED(attached)
        host->detach();
    }

    QVERIFY(!host->isAttached());
}

QTEST_MAIN(TestWallpaperHost)

#include "tst_wallpaper_host.moc"
