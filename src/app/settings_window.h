#pragma once

#include <QObject>
#include <QStringList>

#include <memory>

class QQuickView;

namespace lw::platform {
class IAutostart;
}  // namespace lw::platform

namespace lw::app {

class Settings;

// The settings window, and the short welcome the first run shows.
//
// They are one window because they are the same questions: the first run asks
// the two that cannot wait, and the settings window has those two among the
// rest. Building them separately would mean writing each twice.
//
// Nothing here is applied on closing. Every change takes effect as it is
// made, which is why there is no save button to look for.
class SettingsWindow : public QObject {
    Q_OBJECT

    Q_PROPERTY(QStringList availableThemes READ availableThemes CONSTANT)
    Q_PROPERTY(QStringList availableScreens READ availableScreens NOTIFY screensChanged)
    Q_PROPERTY(bool autostartSupported READ autostartSupported CONSTANT)
    Q_PROPERTY(QString autostartLocation READ autostartLocation CONSTANT)
    Q_PROPERTY(bool firstRun READ isFirstRun NOTIFY firstRunChanged)
    Q_PROPERTY(bool plasmaPluginNeeded READ isPlasmaPluginNeeded CONSTANT)
    Q_PROPERTY(QString logLocation READ logLocation CONSTANT)

public:
    SettingsWindow(Settings& settings,
                   platform::IAutostart* autostart,
                   const QStringList& themes,
                   QObject* parent = nullptr);
    ~SettingsWindow() override;

    // Brings it up, building it the first time. A window nobody has opened
    // costs nothing until they do.
    void show();

    [[nodiscard]] QStringList availableThemes() const;
    [[nodiscard]] QStringList availableScreens() const;
    [[nodiscard]] bool autostartSupported() const;
    [[nodiscard]] QString autostartLocation() const;
    [[nodiscard]] bool isFirstRun() const;
    [[nodiscard]] bool isPlasmaPluginNeeded() const;
    [[nodiscard]] QString logLocation() const;

    // Called from the QML.
    Q_INVOKABLE void finishFirstRun();
    Q_INVOKABLE void openLogFolder() const;
    Q_INVOKABLE void requestClearCache();

signals:
    void screensChanged();
    void firstRunChanged();
    void clearCacheRequested();

private:
    Settings& m_settings;
    platform::IAutostart* m_autostart = nullptr;
    QStringList m_themes;
    std::unique_ptr<QQuickView> m_window;
};

}  // namespace lw::app
