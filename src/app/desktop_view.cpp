#include "app/desktop_view.h"

#include "platform/i_wallpaper_host.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

#include <QColor>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQuickView>
#include <QRectF>
#include <QScreen>
#include <QUrl>
#include <QVariant>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logView, "lw.app.view")

}  // namespace

DesktopView::DesktopView(view::LyricsViewModel& model,
                         platform::IWallpaperHost* host,
                         QObject* parent)
    : QObject(parent), m_model(model), m_host(host) {
    if (m_host == nullptr) {
        return;
    }

    connect(
        m_host, &platform::IWallpaperHost::wallpaperChanged, this, [this] { followWallpaper(); });
    followWallpaper();

    connect(m_host, &platform::IWallpaperHost::targetGeometryChanged, this, [this] { followRoom(); });
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, [this] { followRoom(); });
    followRoom();
}

DesktopView::~DesktopView() = default;

void DesktopView::followRoom() {
    const QScreen* screen = m_screen != nullptr ? m_screen.data() : QGuiApplication::primaryScreen();

    disconnect(m_roomChanged);
    if (screen == nullptr) {
        return;
    }
    m_roomChanged = connect(
        screen, &QScreen::availableGeometryChanged, this, [this] { followRoom(); });

    // In the screen's own terms: the view knows nothing about where its
    // screen sits among the others.
    m_model.setAvailableArea(
        QRectF(screen->availableGeometry().translated(-screen->geometry().topLeft())));
}

void DesktopView::followWallpaper() {
    if (m_host == nullptr) {
        return;
    }

    // The view is sitting where the wallpaper would otherwise have been
    // drawn, so it has to draw it again.
    m_model.setWallpaperUrl(m_host->wallpaperImageUrl());
    m_model.setDesktopColor(m_host->desktopColor());
}

bool DesktopView::show(QString& reason) {
    if (m_host == nullptr) {
        reason = QStringLiteral("this desktop has no place for the application to put a window");
        return false;
    }

    // Before any QML that mentions them is read.
    view::registerQmlTypes();

    m_window = std::make_unique<QQuickView>();
    m_window->setResizeMode(QQuickView::SizeRootObjectToView);
    m_window->setColor(QColor(Qt::black));

    // Scenery rather than a window: no frame, nothing to drag, nothing in the
    // task switcher.
    m_window->setFlags(Qt::FramelessWindowHint);
    m_window->setGeometry(m_host->targetGeometry());

    // The view takes its data as a required property, so it has to be in
    // place before the component is built rather than assigned after.
    m_window->setInitialProperties({{QStringLiteral("lyrics"), QVariant::fromValue(&m_model)}});
    m_window->setSource(QUrl(QStringLiteral("qrc:/lw/view/LyricsView.qml")));

    if (m_window->status() == QQuickView::Error || m_window->rootObject() == nullptr) {
        reason = QStringLiteral("the lyrics view could not be loaded");
        m_window.reset();
        return false;
    }

    // Onto the desktop first, and only then shown. The other way round it
    // stands for a moment as a window of its own over the whole screen, which
    // Windows takes for a game or a film: it puts the taskbar away for it, and
    // does not always bring it back.
    m_window->create();
    if (!m_host->attach(m_window.get())) {
        reason = QStringLiteral("the view could not be placed on the desktop");
        qCWarning(logView) << reason << "\n" << m_host->diagnostics();
        m_window.reset();
        return false;
    }

    // Without taking the keyboard from whatever is being typed in.
    m_window->setProperty("_q_showWithoutActivating", true);
    m_window->show();
    return true;
}

void DesktopView::setScreen(QScreen* screen) {
    if (m_host == nullptr) {
        return;
    }

    // The host moves the window there. Moved from here it would go by where
    // the screen is among the others, and inside the desktop's own window that
    // is somewhere else.
    m_host->setTargetScreen(screen);

    m_screen = screen;
    followRoom();
}

}  // namespace lw::app
