#pragma once

#include "style/style_document.h"

#include <QColor>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>
#include <QtGlobal>

namespace lw::app {

// Everything the user has chosen.
//
// Settings are kept apart from the lyrics cache on purpose: the cache is
// disposable and can be emptied at any time, and nothing in here may be lost
// when it is.
//
// Every setter applies at once and reports the change, because the settings
// window has no save button: what the user does takes effect while they are
// still looking at it.
class Settings : public QObject {
    Q_OBJECT

    // Appearance. The look itself is the style document below; this is only
    // which saved theme it was last loaded from, which is what the editor
    // shows as the current one.
    Q_PROPERTY(QString themeName READ themeName WRITE setThemeName NOTIFY changed)

    // How the window itself is drawn: "light", "dark", or "system" to follow
    // whatever the desktop is set to. Nothing to do with the lyrics.
    Q_PROPERTY(QString editorMode READ editorMode WRITE setEditorMode NOTIFY changed)

    // Sync. Positive means the lyrics should be shown later.
    Q_PROPERTY(qint64 manualOffsetMs READ manualOffsetMs WRITE setManualOffsetMs NOTIFY changed)

    // Whether the styles that can show each word as it is sung do, for the
    // songs whose words are timed. Without it every song is shown line by
    // line.
    Q_PROPERTY(bool wordByWord READ wordByWord WRITE setWordByWord NOTIFY changed)

    // Sources: the players the song is never taken from, each with the name
    // it goes by, so that it can be listed while it is not open.
    Q_PROPERTY(QVariantMap ignoredPlayers READ ignoredPlayers NOTIFY changed)

    // Notifications.
    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled
                   NOTIFY changed)
    Q_PROPERTY(QStringList mutedArtists READ mutedArtists WRITE setMutedArtists NOTIFY changed)

    // Monitors. Empty means the primary one.
    Q_PROPERTY(QString screenName READ screenName WRITE setScreenName NOTIFY changed)

    // The full-screen screens: which one, and the key that opens and closes it
    // from any window, by its portable name. No key means none is listened for.
    Q_PROPERTY(QString screenLook READ screenLook WRITE setScreenLook NOTIFY changed)
    Q_PROPERTY(QString screenKey READ screenKey WRITE setScreenKey NOTIFY changed)

    // What has been chosen about the screens that can be changed: for each of
    // them, by its name, its colours or the set of them, whether two change places,
    // which of its looks it has and whether it goes by the word. Only what was
    // chosen is here; the rest is as the screen itself has it.
    Q_PROPERTY(QVariantMap screenOptions READ screenOptions NOTIFY changed)

    // The pictures made to be shared: the key that opens the window they are
    // made in, and the shape and the ground the last one had.
    Q_PROPERTY(QString shareKey READ shareKey WRITE setShareKey NOTIFY changed)
    Q_PROPERTY(QString shareShape READ shareShape WRITE setShareShape NOTIFY changed)
    Q_PROPERTY(QString shareBackdrop READ shareBackdrop WRITE setShareBackdrop NOTIFY changed)

    // General.
    Q_PROPERTY(bool startOnLogin READ startOnLogin WRITE setStartOnLogin NOTIFY changed)
    Q_PROPERTY(bool checkForUpdates READ checkForUpdates WRITE setCheckForUpdates NOTIFY changed)
    Q_PROPERTY(
        bool pauseBehindWindows READ pauseBehindWindows WRITE setPauseBehindWindows NOTIFY changed)
    Q_PROPERTY(bool lyricsVisible READ lyricsVisible WRITE setLyricsVisible NOTIFY changed)
    Q_PROPERTY(bool firstRunComplete READ firstRunComplete WRITE setFirstRunComplete NOTIFY changed)

public:
    // Raised when the meaning of a setting changes, never for adding one:
    // anything missing already falls back to its default.
    //
    // Version 2 moved the look out of the five appearance settings and into a
    // style document. A version 1 file still has those settings, and they are
    // carried into a document rather than dropped.
    static constexpr int kSchemaVersion = 2;

    explicit Settings(QObject* parent = nullptr);

    // Where settings are kept, which is the platform's configuration
    // directory and never beside the cache.
    [[nodiscard]] static QString defaultPath();

    // Reads a file. A missing one is not a failure: it means a first run, and
    // leaves every setting at its default.
    //
    // A file written by a newer version is read as far as it can be and then
    // left alone: overwriting it would quietly discard settings this build
    // does not know about, which is what a user who went back a version would
    // least expect.
    bool load(const QString& path);
    [[nodiscard]] bool save() const;
    [[nodiscard]] bool saveTo(const QString& path) const;

    [[nodiscard]] QString path() const;
    [[nodiscard]] bool isReadOnly() const;

    [[nodiscard]] QJsonObject toJson() const;
    void fromJson(const QJsonObject& object);

    [[nodiscard]] QString themeName() const;
    void setThemeName(const QString& name);

    // The whole look. Held here rather than in a file of its own so that one
    // save covers everything the user has chosen, and so that carrying an
    // older file forward has the old appearance settings to hand.
    [[nodiscard]] const style::StyleDocument& style() const;
    void setStyle(const style::StyleDocument& document);

    // The settings of the lyric styles, cards and themes not in use just
    // now, by what they are of. See StyleEditor::kept.
    [[nodiscard]] const QHash<QString, style::StyleDocument>& keptStyles() const;
    void setKeptStyles(const QHash<QString, style::StyleDocument>& kept);

    // False when the file said nothing about the look: a first run, or a file
    // written before the style document existed. Whoever is composing the
    // application builds the first document in that case, because it is the
    // only thing that can read the theme the user had chosen.
    [[nodiscard]] bool hasStyle() const;

    // The appearance section of a version 1 file, for building that first
    // document. Empty once a document has been saved.
    [[nodiscard]] QJsonObject legacyAppearance() const;

    [[nodiscard]] qint64 manualOffsetMs() const;
    void setManualOffsetMs(qint64 offsetMs);

    [[nodiscard]] bool wordByWord() const;
    void setWordByWord(bool enabled);

    [[nodiscard]] QVariantMap ignoredPlayers() const;
    Q_INVOKABLE void setPlayerIgnored(const QString& id, const QString& name, bool ignored);

    [[nodiscard]] bool notificationsEnabled() const;
    void setNotificationsEnabled(bool enabled);

    [[nodiscard]] QStringList mutedArtists() const;
    void setMutedArtists(const QStringList& artists);
    Q_INVOKABLE void muteArtist(const QString& artist);
    Q_INVOKABLE void unmuteArtist(const QString& artist);

    [[nodiscard]] QString screenName() const;
    void setScreenName(const QString& name);

    [[nodiscard]] QString screenLook() const;
    void setScreenLook(const QString& look);

    [[nodiscard]] QString screenKey() const;
    void setScreenKey(const QString& key);

    [[nodiscard]] QVariantMap screenOptions() const;
    // A colour, the word album for the one the cover has, a yes or no, or, as look,
    // which of its looks. Anything else is not taken.
    Q_INVOKABLE void setScreenOption(const QString& look, const QString& name, const QVariant& value);
    // As the screen itself has it again: one thing about it, or all of its colours.
    Q_INVOKABLE void unsetScreenOption(const QString& look, const QString& name);
    Q_INVOKABLE void resetScreenColours(const QString& look);

    [[nodiscard]] QString shareKey() const;
    void setShareKey(const QString& key);

    [[nodiscard]] QString shareShape() const;
    void setShareShape(const QString& shape);

    [[nodiscard]] QString shareBackdrop() const;
    void setShareBackdrop(const QString& backdrop);

    [[nodiscard]] bool startOnLogin() const;
    void setStartOnLogin(bool enabled);

    [[nodiscard]] bool checkForUpdates() const;
    void setCheckForUpdates(bool enabled);

    // Whether the drawing stops behind a maximised window too, and not only
    // behind one that has the whole screen.
    [[nodiscard]] bool pauseBehindWindows() const;
    void setPauseBehindWindows(bool enabled);

    // The newest version the user has been told of, so that each is only
    // announced once.
    [[nodiscard]] QString announcedVersion() const;
    void setAnnouncedVersion(const QString& version);

    [[nodiscard]] bool lyricsVisible() const;
    void setLyricsVisible(bool visible);

    [[nodiscard]] bool firstRunComplete() const;
    void setFirstRunComplete(bool complete);

    // Anything but "light" or "dark" is taken as "system".
    [[nodiscard]] QString editorMode() const;
    void setEditorMode(const QString& mode);

signals:
    // One signal for all of them: the settings window applies live, so every
    // change is handled the same way by whoever is listening.
    void changed();

private:
    template<typename T>
    void assign(T& target, const T& value);

    QString m_path;

    // Set when the file came from a newer version, so saving does not discard
    // what this build cannot read.
    bool m_readOnly = false;

    QString m_themeName;
    QString m_editorMode = QStringLiteral("system");

    style::StyleDocument m_style = style::StyleDocument::defaults();
    QHash<QString, style::StyleDocument> m_keptStyles;
    bool m_hasStyle = false;
    QJsonObject m_legacyAppearance;

    qint64 m_manualOffsetMs = 0;
    bool m_wordByWord = true;
    QVariantMap m_ignoredPlayers;

    bool m_notificationsEnabled = true;
    QStringList m_mutedArtists;

    QString m_screenName;

    QString m_screenLook = QStringLiteral("belt");
    QString m_screenKey = QStringLiteral("F9");
    QVariantMap m_screenOptions;

    QString m_shareKey = QStringLiteral("Ctrl+F9");
    QString m_shareShape = QStringLiteral("square");
    QString m_shareBackdrop = QStringLiteral("album");

    bool m_startOnLogin = false;
    bool m_checkForUpdates = true;
    bool m_pauseBehindWindows = false;
    QString m_announcedVersion;
    bool m_lyricsVisible = true;
    bool m_firstRunComplete = false;
};

}  // namespace lw::app
