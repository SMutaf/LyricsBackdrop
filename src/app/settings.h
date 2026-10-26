#pragma once

#include <QColor>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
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

    // Appearance. The theme is a file; these three are the adjustments the
    // settings window offers on top of it, so a user can enlarge the text
    // without having to write a theme.
    Q_PROPERTY(QString themeName READ themeName WRITE setThemeName NOTIFY changed)
    Q_PROPERTY(int fontSizePx READ fontSizePx WRITE setFontSizePx NOTIFY changed)
    Q_PROPERTY(QString horizontalAlignment READ horizontalAlignment WRITE setHorizontalAlignment
                   NOTIFY changed)
    Q_PROPERTY(int linesAbove READ linesAbove WRITE setLinesAbove NOTIFY changed)
    Q_PROPERTY(int linesBelow READ linesBelow WRITE setLinesBelow NOTIFY changed)

    // Sync. Positive means the lyrics should be shown later.
    Q_PROPERTY(qint64 manualOffsetMs READ manualOffsetMs WRITE setManualOffsetMs NOTIFY changed)

    // Sources. Empty means whichever player the rules pick.
    Q_PROPERTY(QString preferredPlayer READ preferredPlayer WRITE setPreferredPlayer NOTIFY changed)

    // Lyrics sources the user has turned off. Kept as the ones that are off
    // rather than the ones that are on, so that a source added in a later
    // version arrives switched on instead of silently missing from
    // everybody's settings file.
    Q_PROPERTY(QStringList disabledLyricsSources READ disabledLyricsSources WRITE
                   setDisabledLyricsSources NOTIFY changed)

    // Notifications.
    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled
                   NOTIFY changed)
    Q_PROPERTY(QStringList mutedArtists READ mutedArtists WRITE setMutedArtists NOTIFY changed)

    // Monitors. Empty means the primary one.
    Q_PROPERTY(QString screenName READ screenName WRITE setScreenName NOTIFY changed)

    // General.
    Q_PROPERTY(bool startOnLogin READ startOnLogin WRITE setStartOnLogin NOTIFY changed)
    Q_PROPERTY(bool lyricsVisible READ lyricsVisible WRITE setLyricsVisible NOTIFY changed)
    Q_PROPERTY(bool firstRunComplete READ firstRunComplete WRITE setFirstRunComplete NOTIFY changed)

public:
    // Raised when the meaning of a setting changes, never for adding one:
    // anything missing already falls back to its default.
    static constexpr int kSchemaVersion = 1;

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

    // The settings that are adjustments to a theme, in the shape a theme
    // file uses, ready to be merged over the theme the user chose.
    [[nodiscard]] QJsonObject themeOverrides() const;

    [[nodiscard]] QString themeName() const;
    void setThemeName(const QString& name);

    [[nodiscard]] int fontSizePx() const;
    void setFontSizePx(int sizePx);

    [[nodiscard]] QString horizontalAlignment() const;
    void setHorizontalAlignment(const QString& alignment);

    [[nodiscard]] int linesAbove() const;
    void setLinesAbove(int lines);

    [[nodiscard]] int linesBelow() const;
    void setLinesBelow(int lines);

    [[nodiscard]] qint64 manualOffsetMs() const;
    void setManualOffsetMs(qint64 offsetMs);

    [[nodiscard]] QString preferredPlayer() const;
    void setPreferredPlayer(const QString& player);

    [[nodiscard]] QStringList disabledLyricsSources() const;
    void setDisabledLyricsSources(const QStringList& ids);

    // Asked per source by the composition root and by the settings window.
    // A source nobody has turned off is on.
    [[nodiscard]] Q_INVOKABLE bool isLyricsSourceEnabled(const QString& id) const;
    Q_INVOKABLE void setLyricsSourceEnabled(const QString& id, bool enabled);

    [[nodiscard]] bool notificationsEnabled() const;
    void setNotificationsEnabled(bool enabled);

    [[nodiscard]] QStringList mutedArtists() const;
    void setMutedArtists(const QStringList& artists);
    Q_INVOKABLE void muteArtist(const QString& artist);
    Q_INVOKABLE void unmuteArtist(const QString& artist);

    [[nodiscard]] QString screenName() const;
    void setScreenName(const QString& name);

    [[nodiscard]] bool startOnLogin() const;
    void setStartOnLogin(bool enabled);

    [[nodiscard]] bool lyricsVisible() const;
    void setLyricsVisible(bool visible);

    [[nodiscard]] bool firstRunComplete() const;
    void setFirstRunComplete(bool complete);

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
    int m_fontSizePx = 0;  // zero means "whatever the theme says"
    QString m_horizontalAlignment;
    int m_linesAbove = -1;  // negative means "whatever the theme says"
    int m_linesBelow = -1;

    qint64 m_manualOffsetMs = 0;
    QString m_preferredPlayer;
    QStringList m_disabledLyricsSources;

    bool m_notificationsEnabled = true;
    QStringList m_mutedArtists;

    QString m_screenName;

    bool m_startOnLogin = false;
    bool m_lyricsVisible = true;
    bool m_firstRunComplete = false;
};

}  // namespace lw::app
