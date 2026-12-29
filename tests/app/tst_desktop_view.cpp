#include "app/desktop_view.h"
#include "platform/i_wallpaper_host.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "view/lyrics_view_model.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QRectF>
#include <QScreen>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QWindow>

using lw::app::DesktopView;

namespace {

// A desktop that notes how the window came to it.
class NotingHost : public lw::platform::IWallpaperHost {
public:
    bool attach(QWindow* window) override {
        attachedWindow = window;
        wasMade = window->handle() != nullptr;
        wasInSight = window->isVisible();
        return takes;
    }
    void detach() override {}
    [[nodiscard]] bool isAttached() const override {
        return !attachedWindow.isNull();
    }

    void setTargetScreen(QScreen* screen) override {
        Q_UNUSED(screen)
    }
    [[nodiscard]] QRect targetGeometry() const override {
        return {0, 0, 640, 360};
    }

    [[nodiscard]] QUrl wallpaperImageUrl() const override {
        return {};
    }
    [[nodiscard]] QColor desktopColor() const override {
        return Qt::darkBlue;
    }
    [[nodiscard]] bool isDesktopVisible() const override {
        return true;
    }
    [[nodiscard]] QString diagnostics() const override {
        return {};
    }

    bool takes = true;
    QPointer<QWindow> attachedWindow;
    bool wasMade = false;
    bool wasInSight = false;
};

}  // namespace

// The window the lyrics on the desktop are in.
class TestDesktopView : public QObject {
    Q_OBJECT

private slots:
    void isPutOnTheDesktopBeforeItIsShown();
    void isNeverShownWhereThereIsNoDesktopForIt();
    void knowsTheRoomOnTheScreenItIsOn();
};

// Shown first, it would stand for a moment as a window of its own over the
// whole screen. Windows takes that for a game or a film and puts the taskbar
// away for it, and does not always bring it back.
void TestDesktopView::isPutOnTheDesktopBeforeItIsShown() {
    lw::state::LyricsStatePublisher publisher;
    lw::state::InProcessStateSource source(publisher);
    lw::view::LyricsViewModel model(source);
    NotingHost host;
    DesktopView view(model, &host);

    QString reason;
    QVERIFY2(view.show(reason), qPrintable(reason));

    QVERIFY(host.wasMade);
    QVERIFY(!host.wasInSight);
    QVERIFY(host.attachedWindow != nullptr);
    QVERIFY(host.attachedWindow->isVisible());
    QCOMPARE(host.attachedWindow->size(), host.targetGeometry().size());
}

void TestDesktopView::isNeverShownWhereThereIsNoDesktopForIt() {
    lw::state::LyricsStatePublisher publisher;
    lw::state::InProcessStateSource source(publisher);
    lw::view::LyricsViewModel model(source);
    NotingHost host;
    host.takes = false;
    DesktopView view(model, &host);

    QString reason;
    QVERIFY(!view.show(reason));
    QVERIFY(!reason.isEmpty());
    QVERIFY(!host.wasInSight);
    QVERIFY(host.attachedWindow.isNull());
}

// What stands along the bottom of the screen stands on the taskbar, and that
// is a matter of which screen it is.
void TestDesktopView::knowsTheRoomOnTheScreenItIsOn() {
    const auto roomOn = [](const QScreen* screen) {
        return QRectF(screen->availableGeometry().translated(-screen->geometry().topLeft()));
    };

    lw::state::LyricsStatePublisher publisher;
    lw::state::InProcessStateSource source(publisher);
    lw::view::LyricsViewModel model(source);
    NotingHost host;
    DesktopView view(model, &host);

    QScreen* first = QGuiApplication::primaryScreen();
    QCOMPARE(model.availableArea(), roomOn(first));

    // The desktop is another size now.
    model.setAvailableArea(QRectF(0, 0, 10, 10));
    emit host.targetGeometryChanged();
    QCOMPARE(model.availableArea(), roomOn(first));

    if (QGuiApplication::screens().size() < 2) {
        QSKIP("there is one screen here");
    }
    QScreen* second = QGuiApplication::screens().at(1);
    QVERIFY(roomOn(second) != roomOn(first));
    view.setScreen(second);
    QCOMPARE(model.availableArea(), roomOn(second));
    view.setScreen(nullptr);
    QCOMPARE(model.availableArea(), roomOn(first));
}

// Not QTEST_MAIN: a second screen has to be there before the application is.
// Only the invented desktop has one to give; a real one is taken as it is.
int main(int argc, char* argv[]) {
    QTemporaryDir directory;
    const QString before = QDir::currentPath();
    if (qgetenv("QT_QPA_PLATFORM") == "offscreen" && directory.isValid()) {
        QFile screens(directory.filePath(QStringLiteral("screens.json")));
        if (screens.open(QIODevice::WriteOnly)) {
            screens.write(R"({"screens": [
                {"name": "one", "x": 0, "y": 0, "width": 1920, "height": 1080,
                 "logicalDpi": 96, "logicalBaseDpi": 96, "dpr": 1},
                {"name": "two", "x": 1920, "y": 100, "width": 1280, "height": 1024,
                 "logicalDpi": 96, "logicalBaseDpi": 96, "dpr": 1}]})");
            screens.close();

            // Named from where it is: a colon in it would end the name.
            QDir::setCurrent(directory.path());
            qputenv("QT_QPA_PLATFORM", "offscreen:configfile=screens.json");
        }
    }
    QGuiApplication app(argc, argv);
    QDir::setCurrent(before);

    TestDesktopView test;
    return QTest::qExec(&test, argc, argv);
}
#include "tst_desktop_view.moc"
