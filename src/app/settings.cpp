#include "app/settings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QLoggingCategory>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logSettings, "lw.app.settings")

const QString kVersionKey = QStringLiteral("schemaVersion");

const QStringList& alignments() {
    static const QStringList values = {
        QStringLiteral("left"),
        QStringLiteral("center"),
        QStringLiteral("right"),
    };
    return values;
}

// Settings files are written by hand often enough that a value out of range
// should look odd rather than break anything.
[[nodiscard]] int readInt(
    const QJsonObject& object, const QString& key, int fallback, int minimum, int maximum) {
    const QJsonValue value = object.value(key);
    if (!value.isDouble()) {
        return fallback;
    }
    return std::clamp(value.toInt(fallback), minimum, maximum);
}

// Carries a file forward from the version it was written at. There is only
// one version so far, so this does nothing yet; it exists so that the first
// change has an obvious place to go, rather than being bolted on later.
void migrate(QJsonObject& object, int fromVersion) {
    Q_UNUSED(object)

    if (fromVersion < Settings::kSchemaVersion) {
        qCInfo(logSettings) << "carrying settings forward from version" << fromVersion;
    }
}

}  // namespace

Settings::Settings(QObject* parent) : QObject(parent) {}

QString Settings::defaultPath() {
    // The configuration directory, never beside the cache: emptying the cache
    // must not be able to touch anything in here.
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (directory.isEmpty()) {
        return {};
    }

    return QDir(directory).filePath(QStringLiteral("settings.json"));
}

QString Settings::path() const {
    return m_path;
}

bool Settings::isReadOnly() const {
    return m_readOnly;
}

template<typename T>
void Settings::assign(T& target, const T& value) {
    if (target == value) {
        return;
    }

    target = value;
    emit changed();
}

bool Settings::load(const QString& filePath) {
    m_path = filePath;
    m_readOnly = false;

    QFile file(filePath);
    if (!file.exists()) {
        // A first run, not a failure.
        qCInfo(logSettings) << "no settings yet; starting from the defaults";
        return true;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCWarning(logSettings) << "could not read" << filePath << file.errorString();
        return false;
    }

    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (!document.isObject()) {
        // Keeping the broken file means it can be looked at, and refusing to
        // write means it is not replaced by defaults behind the user's back.
        qCWarning(logSettings) << "could not parse" << filePath << error.errorString();
        m_readOnly = true;
        return false;
    }

    QJsonObject object = document.object();
    const int version = object.value(kVersionKey).toInt(Settings::kSchemaVersion);

    if (version > Settings::kSchemaVersion) {
        // Written by a newer version. What can be read is read, but saving
        // would quietly throw away everything this build does not know about.
        qCWarning(logSettings) << "settings were written by a newer version" << version
                               << "; they will be used but not changed";
        m_readOnly = true;
    } else {
        migrate(object, version);
    }

    fromJson(object);
    return true;
}

bool Settings::save() const {
    return saveTo(m_path);
}

bool Settings::saveTo(const QString& filePath) const {
    if (filePath.isEmpty()) {
        return false;
    }

    if (m_readOnly) {
        qCWarning(logSettings) << "not writing settings this build cannot fully read";
        return false;
    }

    const QDir directory = QFileInfo(filePath).absoluteDir();
    if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
        qCWarning(logSettings) << "could not create" << directory.absolutePath();
        return false;
    }

    // Written whole or not at all: a crash halfway through must not leave the
    // user with a settings file that cannot be read.
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qCWarning(logSettings) << "could not write" << filePath << file.errorString();
        return false;
    }

    file.write(QJsonDocument(toJson()).toJson(QJsonDocument::Indented));
    return file.commit();
}

QJsonObject Settings::toJson() const {
    QJsonObject appearance;
    appearance.insert(QStringLiteral("theme"), m_themeName);
    appearance.insert(QStringLiteral("fontSizePx"), m_fontSizePx);
    appearance.insert(QStringLiteral("horizontalAlignment"), m_horizontalAlignment);
    appearance.insert(QStringLiteral("linesAbove"), m_linesAbove);
    appearance.insert(QStringLiteral("linesBelow"), m_linesBelow);

    QJsonObject sync;
    sync.insert(QStringLiteral("manualOffsetMs"), static_cast<double>(m_manualOffsetMs));

    QJsonArray disabledLyricsSources;
    for (const QString& id : m_disabledLyricsSources) {
        disabledLyricsSources.append(id);
    }

    QJsonObject sources;
    sources.insert(QStringLiteral("preferredPlayer"), m_preferredPlayer);
    sources.insert(QStringLiteral("disabledLyricsSources"), disabledLyricsSources);

    QJsonArray muted;
    for (const QString& artist : m_mutedArtists) {
        muted.append(artist);
    }

    QJsonObject notifications;
    notifications.insert(QStringLiteral("enabled"), m_notificationsEnabled);
    notifications.insert(QStringLiteral("mutedArtists"), muted);

    QJsonObject monitors;
    monitors.insert(QStringLiteral("screen"), m_screenName);

    QJsonObject general;
    general.insert(QStringLiteral("startOnLogin"), m_startOnLogin);
    general.insert(QStringLiteral("lyricsVisible"), m_lyricsVisible);
    general.insert(QStringLiteral("firstRunComplete"), m_firstRunComplete);

    QJsonObject object;
    object.insert(kVersionKey, kSchemaVersion);
    object.insert(QStringLiteral("appearance"), appearance);
    object.insert(QStringLiteral("sync"), sync);
    object.insert(QStringLiteral("sources"), sources);
    object.insert(QStringLiteral("notifications"), notifications);
    object.insert(QStringLiteral("monitors"), monitors);
    object.insert(QStringLiteral("general"), general);
    return object;
}

void Settings::fromJson(const QJsonObject& object) {
    const QJsonObject appearance = object.value(QStringLiteral("appearance")).toObject();
    m_themeName = appearance.value(QStringLiteral("theme")).toString();
    m_fontSizePx = readInt(appearance, QStringLiteral("fontSizePx"), 0, 0, 400);
    m_linesAbove = readInt(appearance, QStringLiteral("linesAbove"), -1, -1, 12);
    m_linesBelow = readInt(appearance, QStringLiteral("linesBelow"), -1, -1, 12);

    const QString alignment = appearance.value(QStringLiteral("horizontalAlignment")).toString();
    m_horizontalAlignment = alignments().contains(alignment) ? alignment : QString{};

    const QJsonObject sync = object.value(QStringLiteral("sync")).toObject();
    m_manualOffsetMs =
        static_cast<qint64>(sync.value(QStringLiteral("manualOffsetMs")).toDouble(0.0));

    const QJsonObject sources = object.value(QStringLiteral("sources")).toObject();
    m_preferredPlayer = sources.value(QStringLiteral("preferredPlayer")).toString();

    m_disabledLyricsSources.clear();
    const QJsonArray disabledLyricsSources =
        sources.value(QStringLiteral("disabledLyricsSources")).toArray();
    for (const QJsonValue& value : disabledLyricsSources) {
        const QString id = value.toString().trimmed();
        if (!id.isEmpty() && !m_disabledLyricsSources.contains(id, Qt::CaseInsensitive)) {
            m_disabledLyricsSources.append(id);
        }
    }

    const QJsonObject notifications = object.value(QStringLiteral("notifications")).toObject();
    m_notificationsEnabled = notifications.value(QStringLiteral("enabled")).toBool(true);

    m_mutedArtists.clear();
    const QJsonArray muted = notifications.value(QStringLiteral("mutedArtists")).toArray();
    for (const QJsonValue& value : muted) {
        const QString artist = value.toString().trimmed();
        if (!artist.isEmpty() && !m_mutedArtists.contains(artist, Qt::CaseInsensitive)) {
            m_mutedArtists.append(artist);
        }
    }

    const QJsonObject monitors = object.value(QStringLiteral("monitors")).toObject();
    m_screenName = monitors.value(QStringLiteral("screen")).toString();

    const QJsonObject general = object.value(QStringLiteral("general")).toObject();
    m_startOnLogin = general.value(QStringLiteral("startOnLogin")).toBool(false);
    m_lyricsVisible = general.value(QStringLiteral("lyricsVisible")).toBool(true);
    m_firstRunComplete = general.value(QStringLiteral("firstRunComplete")).toBool(false);

    emit changed();
}

QJsonObject Settings::themeOverrides() const {
    // Only what the user actually set. Anything left alone is absent, so the
    // theme's own value survives the merge.
    QJsonObject font;
    if (m_fontSizePx > 0) {
        font.insert(QStringLiteral("sizePx"), m_fontSizePx);
    }

    QJsonObject layout;
    if (!m_horizontalAlignment.isEmpty()) {
        layout.insert(QStringLiteral("horizontalAlignment"), m_horizontalAlignment);
    }
    if (m_linesAbove >= 0) {
        layout.insert(QStringLiteral("linesAbove"), m_linesAbove);
    }
    if (m_linesBelow >= 0) {
        layout.insert(QStringLiteral("linesBelow"), m_linesBelow);
    }

    QJsonObject overrides;
    if (!font.isEmpty()) {
        overrides.insert(QStringLiteral("font"), font);
    }
    if (!layout.isEmpty()) {
        overrides.insert(QStringLiteral("layout"), layout);
    }
    return overrides;
}

QString Settings::themeName() const {
    return m_themeName;
}

void Settings::setThemeName(const QString& name) {
    assign(m_themeName, name);
}

int Settings::fontSizePx() const {
    return m_fontSizePx;
}

void Settings::setFontSizePx(int sizePx) {
    assign(m_fontSizePx, std::clamp(sizePx, 0, 400));
}

QString Settings::horizontalAlignment() const {
    return m_horizontalAlignment;
}

void Settings::setHorizontalAlignment(const QString& alignment) {
    assign(m_horizontalAlignment, alignments().contains(alignment) ? alignment : QString{});
}

int Settings::linesAbove() const {
    return m_linesAbove;
}

void Settings::setLinesAbove(int lines) {
    assign(m_linesAbove, std::clamp(lines, -1, 12));
}

int Settings::linesBelow() const {
    return m_linesBelow;
}

void Settings::setLinesBelow(int lines) {
    assign(m_linesBelow, std::clamp(lines, -1, 12));
}

qint64 Settings::manualOffsetMs() const {
    return m_manualOffsetMs;
}

void Settings::setManualOffsetMs(qint64 offsetMs) {
    // Beyond a few seconds either way this stops being a correction and
    // starts being a different song.
    assign(m_manualOffsetMs, std::clamp<qint64>(offsetMs, -10000, 10000));
}

QString Settings::preferredPlayer() const {
    return m_preferredPlayer;
}

void Settings::setPreferredPlayer(const QString& player) {
    assign(m_preferredPlayer, player);
}

bool Settings::notificationsEnabled() const {
    return m_notificationsEnabled;
}

void Settings::setNotificationsEnabled(bool enabled) {
    assign(m_notificationsEnabled, enabled);
}

QStringList Settings::disabledLyricsSources() const {
    return m_disabledLyricsSources;
}

void Settings::setDisabledLyricsSources(const QStringList& ids) {
    QStringList cleaned;
    for (const QString& id : ids) {
        const QString trimmed = id.trimmed();
        if (!trimmed.isEmpty() && !cleaned.contains(trimmed, Qt::CaseInsensitive)) {
            cleaned.append(trimmed);
        }
    }

    assign(m_disabledLyricsSources, cleaned);
}

bool Settings::isLyricsSourceEnabled(const QString& id) const {
    return !m_disabledLyricsSources.contains(id.trimmed(), Qt::CaseInsensitive);
}

void Settings::setLyricsSourceEnabled(const QString& id, bool enabled) {
    const QString trimmed = id.trimmed();
    if (trimmed.isEmpty() || isLyricsSourceEnabled(trimmed) == enabled) {
        return;
    }

    QStringList disabled = m_disabledLyricsSources;
    if (enabled) {
        disabled.removeIf([&trimmed](const QString& each) {
            return each.compare(trimmed, Qt::CaseInsensitive) == 0;
        });
    } else {
        disabled.append(trimmed);
    }

    setDisabledLyricsSources(disabled);
}

QStringList Settings::mutedArtists() const {
    return m_mutedArtists;
}

void Settings::setMutedArtists(const QStringList& artists) {
    QStringList cleaned;
    for (const QString& artist : artists) {
        const QString trimmed = artist.trimmed();
        if (!trimmed.isEmpty() && !cleaned.contains(trimmed, Qt::CaseInsensitive)) {
            cleaned.append(trimmed);
        }
    }

    assign(m_mutedArtists, cleaned);
}

void Settings::muteArtist(const QString& artist) {
    QStringList artists = m_mutedArtists;
    artists.append(artist);
    setMutedArtists(artists);
}

void Settings::unmuteArtist(const QString& artist) {
    QStringList artists = m_mutedArtists;
    artists.removeIf([&artist](const QString& existing) {
        return QString::compare(existing, artist.trimmed(), Qt::CaseInsensitive) == 0;
    });
    setMutedArtists(artists);
}

QString Settings::screenName() const {
    return m_screenName;
}

void Settings::setScreenName(const QString& name) {
    assign(m_screenName, name);
}

bool Settings::startOnLogin() const {
    return m_startOnLogin;
}

void Settings::setStartOnLogin(bool enabled) {
    assign(m_startOnLogin, enabled);
}

bool Settings::lyricsVisible() const {
    return m_lyricsVisible;
}

void Settings::setLyricsVisible(bool visible) {
    assign(m_lyricsVisible, visible);
}

bool Settings::firstRunComplete() const {
    return m_firstRunComplete;
}

void Settings::setFirstRunComplete(bool complete) {
    assign(m_firstRunComplete, complete);
}

}  // namespace lw::app
