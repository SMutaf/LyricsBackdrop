#include "platform/windows/windows_wallpaper_host.h"

#include <QGuiApplication>
#include <QQuickItem>
#include <QObject>
#include <QQuickWindow>
#include <QRect>
#include <QScopeGuard>
#include <QScreen>
#include <QSignalSpy>
#include <QSize>
#include <QTest>
#include <QWindow>
#include <qpa/qwindowsysteminterface.h>
#include <QtGui/private/qhighdpiscaling_p.h>

#include <windows.h>

using namespace lw;

// Changing the wallpaper makes Windows throw away the window it was drawn
// in, with everything inside it, and make another. The view lives in that
// window, so it goes too, and has to come back by itself.
//
// These need real windows, which the other tests do without. The window they
// take away is one of their own, so nobody's desktop is touched.
class TestDesktopRebuilt : public QObject {
    Q_OBJECT

private slots:
    void coversTheWholeScreen();
    void coversTheWholeScreenAfterTheDisplaysChange();
    void laysItselfOutAgainWhenEverythingIsShownLarger();
    void staysOutOfSightUntilShown();
    void comesBackWhenTheDesktopIsRebuilt();
    void waitsForTheDesktopToBeThere();
    void staysAwayOnceTheWindowIsClosed();
};

namespace {

class StandInDesktop {
public:
    StandInDesktop() {
        build();
    }

    ~StandInDesktop() {
        tearDown();
    }

    StandInDesktop(const StandInDesktop&) = delete;
    StandInDesktop& operator=(const StandInDesktop&) = delete;
    StandInDesktop(StandInDesktop&&) = delete;
    StandInDesktop& operator=(StandInDesktop&&) = delete;

    void build() {
        // Small and in a corner: a view many times its size is cut off at
        // its edges.
        m_window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                   L"Static",
                                   L"stand-in desktop",
                                   WS_POPUP | WS_CLIPCHILDREN,
                                   0,
                                   0,
                                   48,
                                   48,
                                   nullptr,
                                   nullptr,
                                   GetModuleHandleW(nullptr),
                                   nullptr);
        ShowWindow(m_window, SW_SHOWNOACTIVATE);
    }

    void tearDown() {
        if (m_window != nullptr) {
            DestroyWindow(m_window);
            m_window = nullptr;
        }
    }

    [[nodiscard]] HWND window() const {
        return m_window;
    }

    [[nodiscard]] platform::DesktopHost find() const {
        if (m_window == nullptr) {
            return {};
        }
        return {platform::DesktopLayout::WorkerInsideProgman, m_window};
    }

private:
    HWND m_window = nullptr;
};

[[nodiscard]] HWND nativeOf(QWindow& window) {
    return window.handle() != nullptr ? reinterpret_cast<HWND>(window.winId()) : nullptr;
}

[[nodiscard]] bool isInside(QWindow& window, const StandInDesktop& desktop) {
    HWND handle = nativeOf(window);
    return IsWindow(handle) != FALSE && desktop.window() != nullptr &&
           GetAncestor(handle, GA_PARENT) == desktop.window();
}

// The whole of the primary screen in real pixels, asked of Windows and not of
// Qt: where Windows is set to show everything larger, which most laptops are,
// Qt counts in larger pixels, and there are fewer of them.
[[nodiscard]] QRect wholeScreen() {
    return {0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
}

// Where the view is on the stand-in, in real pixels.
[[nodiscard]] QRect placeOf(QWindow& window, const StandInDesktop& desktop) {
    RECT rect{};
    GetWindowRect(nativeOf(window), &rect);
    MapWindowPoints(nullptr, desktop.window(), reinterpret_cast<POINT*>(&rect), 2);
    return {QPoint(rect.left, rect.top), QPoint(rect.right - 1, rect.bottom - 1)};
}

// What Windows says when a display is changed, or when somebody comes back
// to their account from another one, said to this process alone.
void sayTheDisplaysChanged() {
    HWND watcher = nullptr;
    while ((watcher = FindWindowExW(nullptr, watcher, L"LyricsBackdropShellWatcher", nullptr)) !=
           nullptr) {
        DWORD process = 0;
        GetWindowThreadProcessId(watcher, &process);
        if (process == GetCurrentProcessId()) {
            SendMessageW(watcher, WM_DISPLAYCHANGE, 32, 0);
        }
    }
}

// Placed the way the application places it: made, put on the desktop and
// only then shown, so that it is never seen over the whole screen.
void prepare(QWindow& window, const platform::WindowsWallpaperHost& host) {
    window.setFlags(Qt::FramelessWindowHint);
    window.setGeometry(host.targetGeometry());
    window.create();
}

}  // namespace

void TestDesktopRebuilt::coversTheWholeScreen() {
    StandInDesktop desktop;
    platform::WindowsWallpaperHost host([&desktop] { return desktop.find(); });

    QQuickWindow window;
    prepare(window, host);
    QVERIFY(host.attach(&window));
    window.show();

    QCOMPARE(placeOf(window, desktop), wholeScreen());
    // And what is drawn in it is laid out for the same screen.
    QTRY_COMPARE(window.size(), host.targetGeometry().size());
}

void TestDesktopRebuilt::coversTheWholeScreenAfterTheDisplaysChange() {
    StandInDesktop desktop;
    platform::WindowsWallpaperHost host([&desktop] { return desktop.find(); });

    QQuickWindow window;
    prepare(window, host);
    QVERIFY(host.attach(&window));
    window.show();

    // Shrunk, as a change of display can leave it.
    SetWindowPos(nativeOf(window), nullptr, 0, 0, 640, 480, SWP_NOACTIVATE | SWP_NOZORDER);
    sayTheDisplaysChanged();

    QTRY_COMPARE(placeOf(window, desktop), wholeScreen());
    QTRY_COMPARE(window.size(), host.targetGeometry().size());
}

// The size of the text and the rest changed in the Settings of Windows, with
// the lyrics on the desktop: the same pixels, and less room among them.
void TestDesktopRebuilt::laysItselfOutAgainWhenEverythingIsShownLarger() {
    StandInDesktop desktop;
    platform::WindowsWallpaperHost host([&desktop] { return desktop.find(); });

    QQuickWindow window;
    prepare(window, host);
    QVERIFY(host.attach(&window));
    window.show();

    QScreen* screen = QGuiApplication::primaryScreen();
    const QSize before = host.targetGeometry().size();
    // The room what is drawn has, which is told apart from the window's own
    // size: that one is worked out anew each time it is asked for.
    const auto room = [&window] { return window.contentItem()->size().toSize(); };
    QTRY_COMPARE(room(), before);

    const auto showLarger = [screen](qreal scale) {
        QHighDpiScaling::setScreenFactor(screen, scale);
        QWindowSystemInterface::handleScreenLogicalDotsPerInchChange(
            screen, 96 * scale, 96 * scale);
        sayTheDisplaysChanged();
    };
    const auto putBack = qScopeGuard([&showLarger] { showLarger(1.0); });
    showLarger(1.5);

    QVERIFY(host.targetGeometry().width() < before.width());
    QTRY_COMPARE(room(), host.targetGeometry().size());
    QCOMPARE(placeOf(window, desktop), wholeScreen());
}

void TestDesktopRebuilt::staysOutOfSightUntilShown() {
    StandInDesktop desktop;
    platform::WindowsWallpaperHost host([&desktop] { return desktop.find(); });

    QQuickWindow window;
    prepare(window, host);
    QVERIFY(host.attach(&window));

    // Nothing has been drawn in it yet, so there is nothing to see but black.
    QVERIFY(IsWindowVisible(nativeOf(window)) == FALSE);
    window.show();
    QVERIFY(IsWindowVisible(nativeOf(window)) != FALSE);
}

void TestDesktopRebuilt::comesBackWhenTheDesktopIsRebuilt() {
    StandInDesktop desktop;
    platform::WindowsWallpaperHost host([&desktop] { return desktop.find(); });

    QQuickWindow window;
    prepare(window, host);
    QVERIFY(host.attach(&window));
    window.show();
    QVERIFY(isInside(window, desktop));

    // Twice, since a slideshow does it all day.
    for (int change = 0; change < 2; ++change) {
        HWND before = nativeOf(window);
        desktop.tearDown();
        QVERIFY2(IsWindow(before) == FALSE, "the view should have gone with the desktop");
        desktop.build();

        QTRY_VERIFY(isInside(window, desktop));
        QVERIFY(host.isAttached());
        QVERIFY(window.isVisible());
        QVERIFY(IsWindowVisible(nativeOf(window)) != FALSE);

        QCOMPARE(placeOf(window, desktop), wholeScreen());

        // And it draws: a window in the right place showing nothing is no
        // better than none.
        QSignalSpy drawn(&window, &QQuickWindow::frameSwapped);
        window.update();
        QTRY_VERIFY(drawn.count() > 0);
    }
}

void TestDesktopRebuilt::waitsForTheDesktopToBeThere() {
    StandInDesktop desktop;
    platform::WindowsWallpaperHost host([&desktop] { return desktop.find(); });

    QQuickWindow window;
    prepare(window, host);
    QVERIFY(host.attach(&window));
    window.show();

    // Explorer has crashed: there is no desktop at all for a while. The view
    // must not turn up over everything else in the meantime.
    desktop.tearDown();
    QTRY_VERIFY(!host.isAttached());
    QTest::qWait(platform::WindowsWallpaperHost::kReattachDelayMs / 2);
    QVERIFY(IsWindowVisible(nativeOf(window)) == FALSE);

    desktop.build();
    QTRY_VERIFY(isInside(window, desktop));
    QVERIFY(host.isAttached());
    QVERIFY(IsWindowVisible(nativeOf(window)) != FALSE);
}

void TestDesktopRebuilt::staysAwayOnceTheWindowIsClosed() {
    StandInDesktop desktop;
    platform::WindowsWallpaperHost host([&desktop] { return desktop.find(); });

    QWindow window;
    prepare(window, host);
    QVERIFY(host.attach(&window));
    window.show();

    // Closed by us, which looks much the same to Windows as being thrown
    // away. Nothing is to be brought back.
    window.destroy();
    QTest::qWait(platform::WindowsWallpaperHost::kReattachDelayMs / 2);
    QVERIFY(window.handle() == nullptr);
    QVERIFY(!window.isVisible());
}

int main(int argc, char* argv[]) {
    // The rest of the tests run without a display, where there are no
    // windows to take away.
    qputenv("QT_QPA_PLATFORM", "windows");
    QGuiApplication app(argc, argv);
    TestDesktopRebuilt test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_desktop_rebuilt.moc"
