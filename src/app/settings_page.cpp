#include "app/settings_page.h"

#include "app/logging.h"
#include "app/settings.h"
#include "platform/i_autostart.h"

#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QList>
#include <QRegularExpression>
#include <QScreen>
#include <QUrl>

#include <algorithm>

namespace lw::app {

SettingsPage::SettingsPage(Settings& settings, platform::IAutostart* autostart, QObject* parent)
    : QObject(parent), m_settings(settings), m_autostart(autostart) {
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &SettingsPage::screensChanged);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &SettingsPage::screensChanged);
    connect(&m_settings, &Settings::changed, this, &SettingsPage::listPlayers);
    listPlayers();
}

SettingsPage::~SettingsPage() = default;

QStringList SettingsPage::availableScreens() const {
    // An empty first entry is the default the brief asks for: the primary
    // screen, whichever that turns out to be.
    QStringList names{QString{}};
    const QList<QScreen*> screens = QGuiApplication::screens();
    for (const QScreen* screen : screens) {
        names.append(screen->name());
    }
    return names;
}

QStringList SettingsPage::screenLabels() const {
    QStringList labels{QStringLiteral("Primary display")};
    const QList<QScreen*> screens = QGuiApplication::screens();
    for (const QScreen* screen : screens) {
        labels.append(labelFor(static_cast<int>(labels.size()),
                               screen->model(),
                               screen->size() * screen->devicePixelRatio()));
    }
    return labels;
}

QString SettingsPage::labelFor(int number, const QString& model, const QSize& pixels) {
    const QString name = model.trimmed().isEmpty()
                             ? QStringLiteral("Display %1").arg(number)
                             : QStringLiteral("Display %1, %2").arg(number).arg(model.trimmed());
    return QStringLiteral("%1 (%2 × %3)").arg(name).arg(pixels.width()).arg(pixels.height());
}

QString SettingsPage::notices() const {
    QFile file(QStringLiteral(":/lw/app/THIRD_PARTY_NOTICES.md"));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    // Addresses as plain text: Qt gives links in Markdown the desktop's own
    // colour, which cannot be read on every ground here.
    static const QRegularExpression address(QStringLiteral(R"((?<![`\w])(https?://[^\s`,)]*[^\s`,.)]))"));
    QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    bool quoted = false;
    for (QString& line : lines) {
        if (line.startsWith(QLatin1String("```"))) {
            quoted = !quoted;
        } else if (!quoted) {
            line.replace(address, QStringLiteral("`\\1`"));
        }
    }
    return lines.join(QLatin1Char('\n'));
}

bool SettingsPage::autostartSupported() const {
    return m_autostart != nullptr;
}

bool SettingsPage::isFirstRun() const {
    return !m_settings.firstRunComplete();
}

bool SettingsPage::isPlasmaPluginNeeded() const {
    // On KDE the lyrics are a wallpaper the user chooses, so the first run
    // has to say so; everywhere else the application places them itself.
#ifdef Q_OS_WIN
    return false;
#else
    return true;
#endif
}

QString SettingsPage::newVersion() const {
    return m_newVersion;
}

void SettingsPage::setNewVersion(const QString& version) {
    if (m_newVersion != version) {
        m_newVersion = version;
        emit newVersionChanged();
    }
}

QStringList SettingsPage::playerIds() const {
    return m_playerIds;
}

QVariantMap SettingsPage::players() const {
    return m_players;
}

void SettingsPage::setPlayers(const QList<core::MediaPlayer>& open, const QString& followed) {
    m_open = open;
    m_followed = followed;
    listPlayers();
}

void SettingsPage::listPlayers() {
    const QVariantMap ignored = m_settings.ignoredPlayers();
    for (auto player = ignored.constBegin(); player != ignored.constEnd(); ++player) {
        m_seen.insert(player.key(), player.value().toString());
    }
    for (const core::MediaPlayer& player : m_open) {
        m_seen.insert(player.id, player.name);
    }

    QVariantMap players;
    for (auto player = m_seen.constBegin(); player != m_seen.constEnd(); ++player) {
        const auto open = std::find_if(m_open.constBegin(), m_open.constEnd(), [&player](const auto& each) {
            return each.id == player.key();
        });
        const bool isOpen = open != m_open.constEnd();
        players.insert(player.key(),
                       QVariantMap{{QStringLiteral("name"), player.value()},
                                   {QStringLiteral("open"), isOpen},
                                   {QStringLiteral("playing"),
                                    isOpen && open->state == core::PlaybackState::Playing},
                                   {QStringLiteral("paused"),
                                    isOpen && open->state == core::PlaybackState::Paused},
                                   {QStringLiteral("followed"),
                                    isOpen && !m_followed.isEmpty() && player.key() == m_followed}});
    }

    QStringList ids = m_seen.keys();
    std::sort(ids.begin(), ids.end(), [this](const QString& left, const QString& right) {
        const int order = m_seen.value(left).compare(m_seen.value(right), Qt::CaseInsensitive);
        return order != 0 ? order < 0 : left < right;
    });

    // What is said of them first: a row made for a new one reads it at once.
    if (players != m_players) {
        m_players = players;
        emit playersChanged();
    }
    if (ids != m_playerIds) {
        m_playerIds = ids;
        emit playerIdsChanged();
    }
}

void SettingsPage::finishFirstRun() {
    m_settings.setFirstRunComplete(true);
    emit firstRunChanged();
}

void SettingsPage::openLogFolder() const {
    const QString path = Logging::currentPath();
    if (path.isEmpty()) {
        return;
    }

    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}

void SettingsPage::requestClearCache() {
    emit clearCacheRequested();
}

void SettingsPage::requestNewVersion() {
    emit newVersionRequested();
}

}  // namespace lw::app
