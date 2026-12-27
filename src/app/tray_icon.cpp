#include "app/tray_icon.h"

#include "app/app_icon.h"

#include <QAction>
#include <QApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QLoggingCategory>
#include <QMenu>
#include <QStyle>
#include <QSystemTrayIcon>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logTray, "lw.app.tray")

}  // namespace

TrayIcon::TrayIcon(QObject* parent)
    : QObject(parent), m_icon(std::make_unique<QSystemTrayIcon>()),
      m_menu(std::make_unique<QMenu>()) {
    m_versionAction = m_menu->addAction(QString{});
    m_versionAction->setVisible(false);
    connect(m_versionAction, &QAction::triggered, this, &TrayIcon::newVersionRequested);

    m_screenAction = m_menu->addAction(QStringLiteral("Full screen"));
    connect(m_screenAction, &QAction::triggered, this, &TrayIcon::screenRequested);

    m_shareAction = m_menu->addAction(QStringLiteral("Share a picture…"));
    connect(m_shareAction, &QAction::triggered, this, &TrayIcon::shareRequested);

    m_toggleAction = m_menu->addAction(QStringLiteral("Hide lyrics"));
    connect(m_toggleAction, &QAction::triggered, this, &TrayIcon::toggleLyricsRequested);

    m_menu->addSeparator();

    QAction* look = m_menu->addAction(QStringLiteral("Change how the lyrics look…"));
    connect(look, &QAction::triggered, this, &TrayIcon::styleEditorRequested);

    QAction* settings = m_menu->addAction(QStringLiteral("Settings…"));
    connect(settings, &QAction::triggered, this, &TrayIcon::settingsRequested);

    m_menu->addSeparator();

    QAction* quit = m_menu->addAction(QStringLiteral("Quit"));
    connect(quit, &QAction::triggered, this, &TrayIcon::quitRequested);

    m_icon->setIcon(appIcon());
    m_icon->setContextMenu(m_menu.get());
    m_icon->setToolTip(QStringLiteral("LyricsBackdrop"));

    // Clicking the icon opens the window, because an icon that does nothing
    // when clicked is one users click repeatedly.
    connect(m_icon.get(),
            &QSystemTrayIcon::activated,
            this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
                    emit windowRequested();
                }
            });

    connect(m_icon.get(), &QSystemTrayIcon::messageClicked, this, [this] {
        if (m_noticeIsOfVersion) {
            emit newVersionRequested();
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

void TrayIcon::setShareKey(const QString& key) {
    m_shareAction->setText(key.isEmpty() ? QStringLiteral("Share a picture…")
                                         : QStringLiteral("Share a picture…\t%1").arg(key));
}

void TrayIcon::showNotice(const QString& title, const QString& body) {
    if (!m_icon->isVisible()) {
        return;
    }

    m_noticeIsOfVersion = false;
    m_icon->showMessage(title, body, appIcon(), 6000);
}

void TrayIcon::setNewVersion(const QString& version, bool announce) {
    m_versionAction->setText(QStringLiteral("Get version %1…").arg(version));
    m_versionAction->setVisible(true);

    if (announce) {
        showNotice(QStringLiteral("LyricsBackdrop %1 is out").arg(version),
                   QStringLiteral("Click here to get it. Your settings stay as they are."));
        m_noticeIsOfVersion = true;
    }
}

}  // namespace lw::app
