#include "app/tray_icon.h"

#include <QAction>
#include <QApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QLoggingCategory>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QStyle>
#include <QSystemTrayIcon>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logTray, "lw.app.tray")

// Drawn rather than shipped as a file, so there is no icon to install, find
// at runtime or get wrong on one platform. It is a small mark at tray size
// and nothing more elaborate would survive being drawn that small anyway.
[[nodiscard]] QIcon makeIcon() {
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0xf0, 0xf0, 0xf0));

    // Three bars of decreasing length, which reads as lines of text.
    painter.drawRoundedRect(QRectF(10, 16, 44, 7), 3.5, 3.5);
    painter.drawRoundedRect(QRectF(10, 29, 32, 7), 3.5, 3.5);
    painter.drawRoundedRect(QRectF(10, 42, 40, 7), 3.5, 3.5);
    painter.end();

    return QIcon(pixmap);
}

}  // namespace

TrayIcon::TrayIcon(QObject* parent)
    : QObject(parent), m_icon(std::make_unique<QSystemTrayIcon>()),
      m_menu(std::make_unique<QMenu>()) {
    m_screenAction = m_menu->addAction(QStringLiteral("Full screen"));
    connect(m_screenAction, &QAction::triggered, this, &TrayIcon::screenRequested);

    m_toggleAction = m_menu->addAction(QStringLiteral("Hide lyrics"));
    connect(m_toggleAction, &QAction::triggered, this, &TrayIcon::toggleLyricsRequested);

    m_menu->addSeparator();

    QAction* search = m_menu->addAction(QStringLiteral("Search lyrics manually…"));
    connect(search, &QAction::triggered, this, &TrayIcon::manualSearchRequested);

    // The same window, reached from the complaint a user is more likely to
    // have: not "I want to search" but "these are the wrong words".
    QAction* wrong = m_menu->addAction(QStringLiteral("Wrong lyrics? Pick another version…"));
    connect(wrong, &QAction::triggered, this, &TrayIcon::manualSearchRequested);

    m_menu->addSeparator();

    QAction* look = m_menu->addAction(QStringLiteral("Change how the lyrics look…"));
    connect(look, &QAction::triggered, this, &TrayIcon::styleEditorRequested);

    QAction* settings = m_menu->addAction(QStringLiteral("Settings…"));
    connect(settings, &QAction::triggered, this, &TrayIcon::settingsRequested);

    m_menu->addSeparator();

    QAction* quit = m_menu->addAction(QStringLiteral("Quit"));
    connect(quit, &QAction::triggered, this, &TrayIcon::quitRequested);

    m_icon->setIcon(makeIcon());
    m_icon->setContextMenu(m_menu.get());
    m_icon->setToolTip(QStringLiteral("lyrics-wallpaper"));

    connect(m_icon.get(), &QSystemTrayIcon::messageClicked, this, &TrayIcon::noticeClicked);

    // Clicking the icon opens the settings, because an icon that does nothing
    // when clicked is one users click repeatedly.
    connect(m_icon.get(),
            &QSystemTrayIcon::activated,
            this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
                    emit settingsRequested();
                }
            });
}

TrayIcon::~TrayIcon() = default;

bool TrayIcon::show() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qCWarning(logTray) << "this desktop has no system tray";
        return false;
    }

    m_icon->show();
    return true;
}

void TrayIcon::setTooltip(const QString& tooltip) {
    m_icon->setToolTip(tooltip);
}

void TrayIcon::setLyricsVisible(bool visible) {
    m_toggleAction->setText(visible ? QStringLiteral("Hide lyrics")
                                    : QStringLiteral("Show lyrics"));
}

void TrayIcon::setScreenKey(const QString& key) {
    // Written after a tab, which is where a menu puts a key, and not given to
    // the action: the key is listened for elsewhere.
    m_screenAction->setText(key.isEmpty() ? QStringLiteral("Full screen")
                                          : QStringLiteral("Full screen\t%1").arg(key));
}

void TrayIcon::showNotice(const QString& title, const QString& body) {
    if (!m_icon->isVisible()) {
        return;
    }

    m_icon->showMessage(title, body, makeIcon(), 6000);
}

}  // namespace lw::app
