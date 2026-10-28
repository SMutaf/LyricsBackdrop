#include "app/desktop_view.h"

#include "platform/i_wallpaper_host.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

#include <QColor>
#include <QLoggingCategory>
#include <QQuickView>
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
}

DesktopView::~DesktopView() = default;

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

    m_window->show();

    if (!m_host->attach(m_window.get())) {
        reason = QStringLiteral("the view could not be placed on the desktop");
        qCWarning(logView) << reason << "\n" << m_host->diagnostics();
        m_window.reset();
        return false;
    }

    return true;
}

void DesktopView::setScreen(QScreen* screen) {
    if (m_host == nullptr) {
        return;
    }

    m_host->setTargetScreen(screen);
    if (m_window) {
        m_window->setGeometry(m_host->targetGeometry());
    }
}

bool DesktopView::isOnDesktop() const {
    return m_host != nullptr && m_host->isAttached();
}

}  // namespace lw::app
