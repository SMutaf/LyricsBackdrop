#include "app/settings.h"

#include "style/style_migration.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QLoggingCategory>
#include <QMetaType>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logSettings, "lw.app.settings")

const QString kVersionKey = QStringLiteral("schemaVersion");

// The window's own mode, with anything this build does not know read as
// following the desktop.
QString normalisedEditorMode(const QString& mode) {
    if (mode == QStringLiteral("light") || mode == QStringLiteral("dark")) {
        return mode;
    }
    return QStringLiteral("system");
}

// Carries a file forward from the version it was written at.
//
// Nothing is rewritten here. Version 1 kept the look in five appearance
// settings and version 2 keeps it in a style document, and the appearance
// section is read either way: a file with no document is recognised by not
// having one, and the section it does have is what the first document is
// built from.
void migrate(const QJsonObject& object, int fromVersion) {
    Q_UNUSED(object)

    if (fromVersion < Settings::kSchemaVersion) {
        qCInfo(logSettings) << "carrying settings forward from version" << fromVersion;
    }
}

// Something chosen about a screen as it is kept: a yes or no, a colour by its name, or
// which of its looks. Nothing for anything else, and no colour is kept half seen
// through, since there is nothing behind a screen to see.
QVariant screenOption(const QString& name, const QVariant& value) {
    // Which of its looks, and which of its sets of colours.
    if (name == QStringLiteral("look") || name == QStringLiteral("colours")) {
        static const QRegularExpression word(QStringLiteral("^[a-z]{1,20}$"));
        return value.typeId() == QMetaType::QString && word.match(value.toString()).hasMatch() ? value : QVariant{};
    }
    if (value.typeId() == QMetaType::Bool) {
        return value;
    }
    // Whatever the cover of the song that is playing has for it.
    if (value.typeId() == QMetaType::QString && value.toString() == QStringLiteral("album")) {
        return value;
    }
    const QColor colour = value.typeId() == QMetaType::QString
                              ? QColor::fromString(value.toString())
                              : value.value<QColor>();
    return colour.isValid() ? QVariant(colour.name(QColor::HexRgb)) : QVariant{};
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
    appearance.insert(QStringLiteral("editorMode"), m_editorMode);

    QJsonObject sync;
    sync.insert(QStringLiteral("manualOffsetMs"), static_cast<double>(m_manualOffsetMs));
    sync.insert(QStringLiteral("wordByWord"), m_wordByWord);

    QJsonObject sources;
    sources.insert(QStringLiteral("ignoredPlayers"), QJsonObject::fromVariantMap(m_ignoredPlayers));

    QJsonArray muted;
    for (const QString& artist : m_mutedArtists) {
        muted.append(artist);
    }

    QJsonObject notifications;
    notifications.insert(QStringLiteral("enabled"), m_notificationsEnabled);
    notifications.insert(QStringLiteral("mutedArtists"), muted);

    QJsonObject monitors;
    monitors.insert(QStringLiteral("screen"), m_screenName);

    QJsonObject screens;
    screens.insert(QStringLiteral("look"), m_screenLook);
    screens.insert(QStringLiteral("key"), m_screenKey);
    screens.insert(QStringLiteral("options"), QJsonObject::fromVariantMap(m_screenOptions));

    QJsonObject sharing;
    sharing.insert(QStringLiteral("key"), m_shareKey);
    sharing.insert(QStringLiteral("shape"), m_shareShape);
    sharing.insert(QStringLiteral("backdrop"), m_shareBackdrop);

    QJsonObject general;
    general.insert(QStringLiteral("startOnLogin"), m_startOnLogin);
    general.insert(QStringLiteral("checkForUpdates"), m_checkForUpdates);
    general.insert(QStringLiteral("pauseBehindWindows"), m_pauseBehindWindows);
    general.insert(QStringLiteral("announcedVersion"), m_announcedVersion);
    general.insert(QStringLiteral("lyricsVisible"), m_lyricsVisible);
    general.insert(QStringLiteral("firstRunComplete"), m_firstRunComplete);

    QJsonObject keptStyles;
    for (auto it = m_keptStyles.cbegin(); it != m_keptStyles.cend(); ++it) {
        keptStyles.insert(it.key(), it.value().toJson());
    }

    QJsonObject object;
    object.insert(QStringLiteral("keptStyles"), keptStyles);
    object.insert(kVersionKey, kSchemaVersion);
    object.insert(QStringLiteral("appearance"), appearance);
    object.insert(QStringLiteral("style"), m_style.toJson());
    object.insert(QStringLiteral("sync"), sync);
    object.insert(QStringLiteral("sources"), sources);
    object.insert(QStringLiteral("notifications"), notifications);
    object.insert(QStringLiteral("monitors"), monitors);
    object.insert(QStringLiteral("screens"), screens);
    object.insert(QStringLiteral("sharing"), sharing);
    object.insert(QStringLiteral("general"), general);
    return object;
}

void Settings::fromJson(const QJsonObject& object) {
    const QJsonObject appearance = object.value(QStringLiteral("appearance")).toObject();
    m_themeName = appearance.value(QStringLiteral("theme")).toString();
    m_editorMode = normalisedEditorMode(appearance.value(QStringLiteral("editorMode")).toString());

    const QJsonValue style = object.value(QStringLiteral("style"));
    m_hasStyle = style.isObject();

    if (m_hasStyle) {
        QStringList problems;
        m_style = style::readStyleOrLegacy(style.toObject(), &problems);
        for (const QString& problem : problems) {
            qCWarning(logSettings) << "style document:" << problem;
        }
        m_legacyAppearance = {};
    } else {
        // Either a first run or a file from before the document existed. The
        // appearance section is kept so that whoever composes the application
        // can build the first document out of it together with the theme file
        // the user had chosen.
        m_style = style::StyleDocument::defaults();
        m_legacyAppearance = appearance;
    }

    m_keptStyles.clear();
    const QJsonObject keptStyles = object.value(QStringLiteral("keptStyles")).toObject();
    for (auto it = keptStyles.begin(); it != keptStyles.end(); ++it) {
        if (it.value().isObject()) {
            m_keptStyles.insert(it.key(), style::StyleDocument::fromJson(it.value().toObject()));
        }
    }

    const QJsonObject sync = object.value(QStringLiteral("sync")).toObject();
    m_manualOffsetMs =
        static_cast<qint64>(sync.value(QStringLiteral("manualOffsetMs")).toDouble(0.0));
    m_wordByWord = sync.value(QStringLiteral("wordByWord")).toBool(true);

    const QJsonObject sources = object.value(QStringLiteral("sources")).toObject();
    m_ignoredPlayers.clear();
    const QJsonObject ignored = sources.value(QStringLiteral("ignoredPlayers")).toObject();
    for (auto player = ignored.constBegin(); player != ignored.constEnd(); ++player) {
        if (!player.key().isEmpty()) {
            const QString name = player.value().toString();
            m_ignoredPlayers.insert(player.key(), name.isEmpty() ? player.key() : name);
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

    const QJsonObject screens = object.value(QStringLiteral("screens")).toObject();
    m_screenLook = screens.value(QStringLiteral("look")).toString(QStringLiteral("belt"));
    m_screenKey = screens.value(QStringLiteral("key")).toString(QStringLiteral("F9"));

    // One of those there are, whatever the file says.
    const QJsonObject sharing = object.value(QStringLiteral("sharing")).toObject();
    m_shareKey = sharing.value(QStringLiteral("key")).toString(QStringLiteral("Ctrl+F9"));
    m_shareShape = sharing.value(QStringLiteral("shape")).toString();
    if (m_shareShape != QStringLiteral("wide") && m_shareShape != QStringLiteral("story")) {
        m_shareShape = QStringLiteral("square");
    }
    m_shareBackdrop = sharing.value(QStringLiteral("backdrop")).toString() == QStringLiteral("wallpaper")
                          ? QStringLiteral("wallpaper")
                          : QStringLiteral("album");

    m_screenOptions.clear();
    const QVariantMap looks = screens.value(QStringLiteral("options")).toObject().toVariantMap();
    for (auto look = looks.cbegin(); look != looks.cend(); ++look) {
        QVariantMap kept;
        const QVariantMap options = look.value().toMap();
        for (auto option = options.cbegin(); option != options.cend(); ++option) {
            const QVariant value = screenOption(option.key(), option.value());
            if (value.isValid()) {
                kept.insert(option.key(), value);
            }
        }
        if (!kept.isEmpty()) {
            m_screenOptions.insert(look.key(), kept);
        }
    }

    const QJsonObject general = object.value(QStringLiteral("general")).toObject();
    m_startOnLogin = general.value(QStringLiteral("startOnLogin")).toBool(false);
    m_checkForUpdates = general.value(QStringLiteral("checkForUpdates")).toBool(true);
    m_pauseBehindWindows = general.value(QStringLiteral("pauseBehindWindows")).toBool(false);
    m_announcedVersion = general.value(QStringLiteral("announcedVersion")).toString();
    m_lyricsVisible = general.value(QStringLiteral("lyricsVisible")).toBool(true);
    m_firstRunComplete = general.value(QStringLiteral("firstRunComplete")).toBool(false);

    emit changed();
}

QString Settings::themeName() const {
    return m_themeName;
}

void Settings::setThemeName(const QString& name) {
    assign(m_themeName, name);
}

const style::StyleDocument& Settings::style() const {
    return m_style;
}

void Settings::setStyle(const style::StyleDocument& document) {
    if (m_style == document && m_hasStyle) {
        return;
    }

    m_style = document;

    // Once there is a document, the old appearance settings have nothing left
    // to say and must not be applied a second time.
    m_hasStyle = true;
    m_legacyAppearance = {};

    emit changed();
}

const QHash<QString, style::StyleDocument>& Settings::keptStyles() const {
    return m_keptStyles;
}

void Settings::setKeptStyles(const QHash<QString, style::StyleDocument>& kept) {
    assign(m_keptStyles, kept);
}

bool Settings::hasStyle() const {
    return m_hasStyle;
}

QJsonObject Settings::legacyAppearance() const {
    return m_legacyAppearance;
}

qint64 Settings::manualOffsetMs() const {
    return m_manualOffsetMs;
}

void Settings::setManualOffsetMs(qint64 offsetMs) {
    // Beyond a few seconds either way this stops being a correction and
    // starts being a different song.
    assign(m_manualOffsetMs, std::clamp<qint64>(offsetMs, -10000, 10000));
}

bool Settings::wordByWord() const {
    return m_wordByWord;
}

void Settings::setWordByWord(bool enabled) {
    assign(m_wordByWord, enabled);
}

QVariantMap Settings::ignoredPlayers() const {
    return m_ignoredPlayers;
}

void Settings::setPlayerIgnored(const QString& id, const QString& name, bool ignored) {
    if (id.isEmpty()) {
        return;
    }

    QVariantMap players = m_ignoredPlayers;
    if (ignored) {
        players.insert(id, name.isEmpty() ? id : name);
    } else {
        players.remove(id);
    }
    assign(m_ignoredPlayers, players);
}

bool Settings::notificationsEnabled() const {
    return m_notificationsEnabled;
}

void Settings::setNotificationsEnabled(bool enabled) {
    assign(m_notificationsEnabled, enabled);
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

QString Settings::screenLook() const {
    return m_screenLook;
}

void Settings::setScreenLook(const QString& look) {
    assign(m_screenLook, look);
}

QString Settings::screenKey() const {
    return m_screenKey;
}

void Settings::setScreenKey(const QString& key) {
    assign(m_screenKey, key);
}

QVariantMap Settings::screenOptions() const {
    return m_screenOptions;
}

void Settings::setScreenOption(const QString& look, const QString& name, const QVariant& value) {
    const QVariant kept = screenOption(name, value);
    if (look.isEmpty() || name.isEmpty() || !kept.isValid()) {
        return;
    }

    QVariantMap options = m_screenOptions;
    QVariantMap own = options.value(look).toMap();
    own.insert(name, kept);
    options.insert(look, own);
    assign(m_screenOptions, options);
}

void Settings::unsetScreenOption(const QString& look, const QString& name) {
    QVariantMap options = m_screenOptions;
    QVariantMap own = options.value(look).toMap();
    own.remove(name);
    if (own.isEmpty()) {
        options.remove(look);
    } else {
        options.insert(look, own);
    }
    assign(m_screenOptions, options);
}

void Settings::resetScreenColours(const QString& look) {
    // Which of its looks a screen has, and whether it goes by the word, are not colours.
    QVariantMap options = m_screenOptions;
    const QVariantMap own = options.take(look).toMap();
    QVariantMap kept;
    for (const QString& name : {QStringLiteral("look"), QStringLiteral("words")}) {
        if (own.contains(name)) {
            kept.insert(name, own.value(name));
        }
    }
    if (!kept.isEmpty()) {
        options.insert(look, kept);
    }
    assign(m_screenOptions, options);
}

QString Settings::shareKey() const {
    return m_shareKey;
}

void Settings::setShareKey(const QString& key) {
    assign(m_shareKey, key);
}

QString Settings::shareShape() const {
    return m_shareShape;
}

void Settings::setShareShape(const QString& shape) {
    assign(m_shareShape, shape);
}

QString Settings::shareBackdrop() const {
    return m_shareBackdrop;
}

void Settings::setShareBackdrop(const QString& backdrop) {
    assign(m_shareBackdrop, backdrop);
}

bool Settings::startOnLogin() const {
    return m_startOnLogin;
}

void Settings::setStartOnLogin(bool enabled) {
    assign(m_startOnLogin, enabled);
}

bool Settings::checkForUpdates() const {
    return m_checkForUpdates;
}

void Settings::setCheckForUpdates(bool enabled) {
    assign(m_checkForUpdates, enabled);
}

bool Settings::pauseBehindWindows() const {
    return m_pauseBehindWindows;
}

void Settings::setPauseBehindWindows(bool enabled) {
    assign(m_pauseBehindWindows, enabled);
}

QString Settings::announcedVersion() const {
    return m_announcedVersion;
}

void Settings::setAnnouncedVersion(const QString& version) {
    assign(m_announcedVersion, version);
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

QString Settings::editorMode() const {
    return m_editorMode;
}

void Settings::setEditorMode(const QString& mode) {
    assign(m_editorMode, normalisedEditorMode(mode));
}

}  // namespace lw::app
