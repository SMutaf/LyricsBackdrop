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

#include <QLoggingCategory>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QRect>
#include <QScreen>
#include <QSize>
#include <QUrl>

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
      m_screens(screens), m_share(share) {}

MainWindow::~MainWindow() = default;

QSize MainWindow::fitting(const QSize& wanted, const QSize& room) {
    return wanted.boundedTo(room);
}

void MainWindow::show(const QString& section) {
    if (!m_window) {
        m_window = std::make_unique<QQuickView>();
        m_window->setTitle(QStringLiteral("lyrics-wallpaper"));
        m_window->setResizeMode(QQuickView::SizeRootObjectToView);

        // In the middle of the display, and never larger than what it has
        // left beside the taskbar.
        QRect room = m_window->screen() != nullptr ? m_window->screen()->availableGeometry()
                                                   : QRect(0, 0, kWidth, kHeight + kFrameHeight);
        const QSize inside = room.size() - QSize(kFrameWidth, kFrameHeight);
        const QSize size = fitting(QSize(kWidth, kHeight), inside);
        m_window->setMinimumSize(fitting(QSize(kMinimumWidth, kMinimumHeight), inside));
        m_window->resize(size);
        m_window->setPosition(room.x() + (room.width() - size.width()) / 2,
                              room.y() + (room.height() - size.height() - kFrameHeight) / 2 + kTitleHeight);

        connect(m_window.get(), &QWindow::visibilityChanged, this, [this] {
            emit openChanged(isOpen());
        });

        m_window->rootContext()->setContextProperty(QStringLiteral("editor"), &m_editor);
        m_window->rootContext()->setContextProperty(QStringLiteral("preview"), &m_preview);
        m_window->rootContext()->setContextProperty(QStringLiteral("themes"), &m_themes);
        m_window->rootContext()->setContextProperty(QStringLiteral("lyricStyles"), &m_lyricStyles);
        m_window->rootContext()->setContextProperty(QStringLiteral("cardStyles"), &m_cardStyles);
        m_window->rootContext()->setContextProperty(QStringLiteral("settings"), &m_settings);
        m_window->rootContext()->setContextProperty(QStringLiteral("machine"), &m_page);
        m_window->rootContext()->setContextProperty(QStringLiteral("desktopIcons"), &m_icons);
        m_window->rootContext()->setContextProperty(QStringLiteral("screenShow"), &m_screens);
        m_window->rootContext()->setContextProperty(QStringLiteral("share"), &m_share);
        m_window->setSource(QUrl(QStringLiteral("qrc:/lw/app/MainWindow.qml")));

        if (m_window->status() == QQuickView::Error) {
            qCWarning(logWindow) << "the window could not be loaded";
            m_window.reset();
            return;
        }
    }

    if (QQuickItem* root = m_window->rootObject(); root != nullptr && !section.isEmpty()) {
        root->setProperty("section", section);
    }

    m_window->show();
    m_window->raise();
    m_window->requestActivate();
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
