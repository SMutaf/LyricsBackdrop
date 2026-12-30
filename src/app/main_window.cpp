#include "app/main_window.h"

#include "app/desktop_icon_model.h"
#include "app/lyric_style_model.h"
#include "app/screen_window.h"
#include "app/settings.h"
#include "app/settings_page.h"
#include "app/share_window.h"
#include "app/style_editor.h"
#include "app/style_preview.h"
#include "app/theme_model.h"
#include "platform/bring_to_front.h"
#include "platform/give_back_memory.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QRect>
#include <QScreen>
#include <QSize>
#include <QUrl>

#include <chrono>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logWindow, "lw.app.window")

// Wide enough for the preview to be the size of the window rather than a
// thumbnail beside the controls, which is the whole point of the layout.
constexpr int kWidth = 1340;
constexpr int kHeight = 840;

constexpr int kMinimumWidth = 1080;
constexpr int kMinimumHeight = 660;

// What the desktop puts round a window, with a little to spare: how much is
// not known until it has been shown.
constexpr int kTitleHeight = 32;
constexpr int kFrameWidth = 16;
constexpr int kFrameHeight = kTitleHeight + 8;

// How long after a closing the memory is given back. Long enough for the window
// to be gone, and for somebody who only blinked to have opened it again.
constexpr std::chrono::seconds kSettled{3};

}  // namespace

MainWindow::MainWindow(StyleEditor& editor,
                       StylePreview& preview,
                       ThemeModel& themes,
                       LyricStyleModel& lyricStyles,
                       LyricStyleModel& cardStyles,
                       Settings& settings,
                       SettingsPage& page,
                       DesktopIconModel& icons,
                       ScreenWindow& screens,
                       ShareWindow& share,
                       QObject* parent)
    : QObject(parent), m_editor(editor), m_preview(preview), m_themes(themes),
      m_lyricStyles(lyricStyles), m_cardStyles(cardStyles), m_settings(settings), m_page(page), m_icons(icons),
      m_screens(screens), m_share(share) {
    m_closed.setObjectName(QStringLiteral("closed"));
    m_closed.setSingleShot(true);
    m_closed.setInterval(kSettled);
    connect(&m_closed, &QTimer::timeout, this, [] { platform::giveBackUnusedMemory(); });
}

MainWindow::~MainWindow() {
    // Still open, it goes out of sight as it goes, which is not a closing to
    // answer.
    if (m_window) {
        m_window->disconnect(this);
    }
}

QSize MainWindow::fitting(const QSize& wanted, const QSize& room) {
    return wanted.boundedTo(room);
}

bool MainWindow::build() {
    auto window = std::make_unique<QQuickView>();
    window->setTitle(QStringLiteral("LyricsBackdrop"));
    window->setResizeMode(QQuickView::SizeRootObjectToView);

    // In the middle of the display, and never larger than what it has
    // left beside the taskbar.
    const QRect room = window->screen() != nullptr ? window->screen()->availableGeometry()
                                                   : QRect(0, 0, kWidth, kHeight + kFrameHeight);
    const QSize inside = room.size() - QSize(kFrameWidth, kFrameHeight);
    const QSize size = fitting(QSize(kWidth, kHeight), inside);
    window->setMinimumSize(fitting(QSize(kMinimumWidth, kMinimumHeight), inside));
    window->resize(size);
    window->setPosition(room.x() + (room.width() - size.width()) / 2,
                        room.y() + (room.height() - size.height() - kFrameHeight) / 2 + kTitleHeight);

    // Or where it was left, if there is still a display there that holds it.
    const QScreen* there = m_place.isValid() ? QGuiApplication::screenAt(m_place.center()) : nullptr;
    if (there != nullptr && fitting(m_place.size(), there->availableGeometry().size()) == m_place.size()) {
        window->setGeometry(m_place);
    }
    if (m_maximised) {
        window->setWindowStates(Qt::WindowMaximized);
    }

    window->rootContext()->setContextProperty(QStringLiteral("editor"), &m_editor);
    window->rootContext()->setContextProperty(QStringLiteral("preview"), &m_preview);
    window->rootContext()->setContextProperty(QStringLiteral("themes"), &m_themes);
    window->rootContext()->setContextProperty(QStringLiteral("lyricStyles"), &m_lyricStyles);
    window->rootContext()->setContextProperty(QStringLiteral("cardStyles"), &m_cardStyles);
    window->rootContext()->setContextProperty(QStringLiteral("settings"), &m_settings);
    window->rootContext()->setContextProperty(QStringLiteral("machine"), &m_page);
    window->rootContext()->setContextProperty(QStringLiteral("desktopIcons"), &m_icons);
    window->rootContext()->setContextProperty(QStringLiteral("screenShow"), &m_screens);
    window->rootContext()->setContextProperty(QStringLiteral("share"), &m_share);
    window->setSource(QUrl(QStringLiteral("qrc:/lw/app/MainWindow.qml")));

    if (window->status() == QQuickView::Error) {
        qCWarning(logWindow) << "the window could not be loaded";
        return false;
    }

    connect(window.get(), &QWindow::visibilityChanged, this, [this](QWindow::Visibility shown) {
        if (shown == QWindow::Hidden) {
            takeDown();
        }
        emit openChanged(isOpen());
    });

    m_window = std::move(window);
    return true;
}

void MainWindow::takeDown() {
    if (!m_window) {
        return;
    }

    m_maximised = m_window->windowStates().testFlag(Qt::WindowMaximized);
    if (m_window->windowStates() == Qt::WindowNoState) {
        m_place = m_window->geometry();
    }

    // Later rather than now, because it is closed from inside itself.
    QQuickView* window = m_window.release();
    window->disconnect(this);
    window->deleteLater();
    m_closed.start();
}

void MainWindow::show(const QString& section) {
    m_closed.stop();

    if (!m_window && !build()) {
        return;
    }

    if (QQuickItem* root = m_window->rootObject(); root != nullptr && !section.isEmpty()) {
        root->setProperty("section", section);
    }

    // Shown plainly, a window that fills the display would shrink.
    if (m_window->windowStates().testFlag(Qt::WindowMaximized)) {
        m_window->showMaximized();
    } else {
        m_window->show();
    }
    platform::bringToFront(*m_window);
}

bool MainWindow::isOpen() const {
    if (m_window == nullptr) {
        return false;
    }
    const QWindow::Visibility shown = m_window->visibility();
    return shown != QWindow::Hidden && shown != QWindow::Minimized;
}

bool MainWindow::isVisible() const {
    return m_window != nullptr && m_window->isVisible();
}

}  // namespace lw::app
