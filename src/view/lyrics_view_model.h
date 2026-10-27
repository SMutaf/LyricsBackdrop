#pragma once

#include "core/enums.h"
#include "core/i_rhythm_source.h"
#include "style/style_model.h"

#include <QColor>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace lw::state {
class ILyricsStateSource;
}  // namespace lw::state

namespace lw::view {

// What the QML reads.
//
// It turns the state stream into plain properties, and that is all it does:
// no decisions about what to show, which belong to the style document and the
// QML, and no knowledge of where the state came from. The view behaves
// identically whether the application is in this process or at the other end
// of a socket, because this is the only thing it ever talks to.
class LyricsViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString trackTitle READ trackTitle NOTIFY trackChanged)
    Q_PROPERTY(QString trackArtist READ trackArtist NOTIFY trackChanged)

    // The lines as text, which is all the view draws. Timestamps stay behind:
    // deciding which line is current is the engine's job and is already done.
    //
    // Lyrics with no timestamps are split into lines here as well, so that the
    // view draws one kind of thing. Without that, a block of unsynced text is
    // a single item the height of the whole song, which is exactly what used
    // to run off the screen.
    Q_PROPERTY(QStringList lines READ lines NOTIFY linesChanged)
    Q_PROPERTY(QString plainText READ plainText NOTIFY linesChanged)
    Q_PROPERTY(bool hasSyncedLyrics READ hasSyncedLyrics NOTIFY linesChanged)
    Q_PROPERTY(bool hasLyrics READ hasLyrics NOTIFY linesChanged)

    Q_PROPERTY(int activeLineIndex READ activeLineIndex NOTIFY activeLineChanged)

    Q_PROPERTY(bool playing READ isPlaying NOTIFY playbackChanged)
    Q_PROPERTY(bool paused READ isPaused NOTIFY playbackChanged)

    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(QStringList statusTags READ statusTags NOTIFY statusChanged)

    Q_PROPERTY(bool lyricsVisible READ lyricsVisible NOTIFY lyricsVisibleChanged)
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectedChanged)

    // The user's own wallpaper, drawn as the bottom layer. The wallpaper host
    // supplies it; until it does, the view draws nothing underneath, which is
    // correct for a window that is already sitting on the desktop.
    Q_PROPERTY(QUrl wallpaperUrl READ wallpaperUrl WRITE setWallpaperUrl NOTIFY wallpaperUrlChanged)

    // What is behind the wallpaper image, and the whole background when
    // there is no image at all. A desktop set to a plain colour is common,
    // and drawing black over it would be as wrong as drawing nothing.
    Q_PROPERTY(
        QColor desktopColor READ desktopColor WRITE setDesktopColor NOTIFY desktopColorChanged)

    // False while something covers the desktop. Everything that animates
    // stops, because animating what nobody can see is the one thing this
    // application must never spend a frame on.
    //
    // It comes down the stream rather than being set here: when the view runs
    // inside the desktop shell, the application is the only thing that can
    // know.
    Q_PROPERTY(bool desktopVisible READ isDesktopVisible NOTIFY desktopVisibleChanged)

    // A colour taken from the album art of what is playing, or a fully
    // transparent one when there is none. Transparent rather than invalid,
    // because an invalid QColor still reports full alpha and reads as black
    // everywhere it is used. The style document decides whether to use it;
    // this only says what it is.
    Q_PROPERTY(QColor accentColor READ accentColor NOTIFY accentColorChanged)

    // The look, as the document the view renders.
    Q_PROPERTY(lw::style::StyleModel* style READ style CONSTANT)

    // Where the beat comes from. Silent until something is listening, so
    // anything bound to it stands still rather than guessing.
    Q_PROPERTY(lw::core::IRhythmSource* rhythm READ rhythm NOTIFY rhythmChanged)

public:
    // The source must outlive this object.
    explicit LyricsViewModel(state::ILyricsStateSource& source, QObject* parent = nullptr);

    [[nodiscard]] QString trackTitle() const;
    [[nodiscard]] QString trackArtist() const;

    [[nodiscard]] QStringList lines() const;
    [[nodiscard]] QString plainText() const;
    [[nodiscard]] bool hasSyncedLyrics() const;
    [[nodiscard]] bool hasLyrics() const;

    [[nodiscard]] int activeLineIndex() const;

    [[nodiscard]] bool isPlaying() const;
    [[nodiscard]] bool isPaused() const;

    [[nodiscard]] QString statusMessage() const;
    [[nodiscard]] QStringList statusTags() const;

    [[nodiscard]] bool lyricsVisible() const;
    [[nodiscard]] bool isConnected() const;

    [[nodiscard]] QUrl wallpaperUrl() const;
    void setWallpaperUrl(const QUrl& url);

    [[nodiscard]] QColor desktopColor() const;
    void setDesktopColor(const QColor& color);

    [[nodiscard]] bool isDesktopVisible() const;

    [[nodiscard]] QColor accentColor() const;

    [[nodiscard]] style::StyleModel* style();
    [[nodiscard]] core::IRhythmSource* rhythm();

    // Whose beat to follow. Null puts it back on the silent one, which is
    // what a desktop with no capture uses for good. The source must outlive
    // this object.
    void setRhythmSource(core::IRhythmSource* source);

signals:
    void trackChanged();
    void linesChanged();
    void activeLineChanged();
    void playbackChanged();
    void statusChanged();
    void lyricsVisibleChanged();
    void connectedChanged();
    void wallpaperUrlChanged();
    void desktopColorChanged();
    void desktopVisibleChanged();
    void accentColorChanged();
    void rhythmChanged();

private:
    void refreshEverything();
    void onLyricsChanged();

    state::ILyricsStateSource& m_source;
    style::StyleModel m_style;
    core::SilentRhythmSource m_silentRhythm;
    core::IRhythmSource* m_rhythm = nullptr;

    QStringList m_lines;
    QString m_plainText;
    bool m_synced = false;

    QUrl m_wallpaperUrl;
    QColor m_desktopColor = Qt::transparent;
};

}  // namespace lw::view
