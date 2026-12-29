#include "app/desktop_view.h"
#include "platform/i_wallpaper_host.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "view/lyrics_view_model.h"

#include <QColor>
#include <QGuiApplication>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QScreen>
#include <QString>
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

QTEST_MAIN(TestDesktopView)
#include "tst_desktop_view.moc"
