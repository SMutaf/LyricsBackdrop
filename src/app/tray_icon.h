#pragma once

#include <QObject>
#include <QString>

#include <memory>

class QAction;
class QMenu;
class QSystemTrayIcon;

namespace lw::app {

// The tray icon and its menu, which is the whole of the application's user
// interface while it is running.
//
// It decides nothing. Every item reports what the user asked for and the
// composition root does it, so the menu can be read as a list of what the
// application offers.
class TrayIcon : public QObject {
    Q_OBJECT

public:
    explicit TrayIcon(QObject* parent = nullptr);
    ~TrayIcon() override;

    // False when the desktop has no tray. The application still works; there
    // is simply no way to reach the menu, which the caller should say.
    [[nodiscard]] bool show();

    // What is playing and the latest thing worth saying about it.
    void setTooltip(const QString& tooltip);

    // Keeps the menu reading as what will happen, not as what is true now.
    void setLyricsVisible(bool visible);

    // The key that opens the full screen, shown beside it, or none.
    void setScreenKey(const QString& key);

    // The same for the one that opens the window a picture is made in.
    void setShareKey(const QString& key);

    // Shows a desktop notification. The one status worth interrupting a user
    // over is that a song they are playing has no lyrics.
    void showNotice(const QString& title, const QString& body);

    // A newer version is to be had: an entry at the top of the menu from now
    // on, and a notice of it when it is news.
    void setNewVersion(const QString& version, bool announce);

signals:
    void screenRequested();
    void shareRequested();
    void windowRequested();
    void settingsRequested();
    void styleEditorRequested();
    void toggleLyricsRequested();
    void quitRequested();
    void newVersionRequested();

private:
    std::unique_ptr<QSystemTrayIcon> m_icon;
    std::unique_ptr<QMenu> m_menu;
    QAction* m_toggleAction = nullptr;
    QAction* m_screenAction = nullptr;
    QAction* m_shareAction = nullptr;
    QAction* m_versionAction = nullptr;

    // Whether the notice last shown was of a new version, which is the only
    // one there is something to press for.
    bool m_noticeIsOfVersion = false;
};

}  // namespace lw::app
