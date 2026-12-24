#pragma once

#include "core/enums.h"
#include "core/i_rhythm_source.h"
#include "core/lyric_timing.h"
#include "core/monotonic_clock.h"
#include "style/style_model.h"

#include <QColor>
#include <QList>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QtGlobal>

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

    // How long the song is, as the player says, or zero where it does not:
    // a live stream, or a player that has not got to it yet.
    Q_PROPERTY(qint64 trackDurationMs READ trackDurationMs NOTIFY trackChanged)

    // The lines as text, which is all the view draws. Timestamps stay behind:
    // deciding which line is current is the engine's job and is already done.
    //
    // Lyrics with no timestamps are split into lines here as well, so that the
    // view draws one kind of thing. Without that, a block of unsynced text is
    // a single item the height of the whole song, which is exactly what used
    // to run off the screen.
    Q_PROPERTY(QStringList lines READ lines NOTIFY linesChanged)
    // When each of those lines begins, in milliseconds of the song, for a view
    // that has to know what is coming: a screen takes a line away a moment
    // before the next one, and shows something else over a long silence. Empty
    // for lyrics that do not say.
    Q_PROPERTY(QVariantList lineTimes READ lineTimes NOTIFY linesChanged)

    // For each of those lines, its words with the moment each is sung, as
    // activeWords has them -- but only where the lyrics say so. A line they
    // say nothing of the words of has an empty list here, and a view shows it
    // as a line: when its words are sung is not known, and is not guessed.
    Q_PROPERTY(QVariantList lineWords READ lineWords NOTIFY linesChanged)
    Q_PROPERTY(QString plainText READ plainText NOTIFY linesChanged)
    Q_PROPERTY(bool hasSyncedLyrics READ hasSyncedLyrics NOTIFY linesChanged)
    Q_PROPERTY(bool hasLyrics READ hasLyrics NOTIFY linesChanged)

    Q_PROPERTY(int activeLineIndex READ activeLineIndex NOTIFY activeLineChanged)

    // The current line's words, each with the moment it is sung: a list of
    // maps of text, startMs and endMs. Worked out when the line becomes
    // current, because a line drawn word by word asks for this on every
    // frame and the answer does not change between them.
    //
    // Empty for lyrics with no timestamps, and for a line with no words.
    Q_PROPERTY(QVariantList activeWords READ activeWords NOTIFY activeLineChanged)

    // When the current line starts and when its last word is done, in the
    // same milliseconds as the position.
    Q_PROPERTY(qint64 activeLineStartMs READ activeLineStartMs NOTIFY activeLineChanged)
    Q_PROPERTY(qint64 activeLineEndMs READ activeLineEndMs NOTIFY activeLineChanged)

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

    // A colour taken from the wallpaper itself, the same way one is taken
    // from album art, or a fully transparent one when there is no
    // wallpaper to take one from. Worked out when the wallpaper changes,
    // which is almost never.
    Q_PROPERTY(QColor wallpaperColor READ wallpaperColor NOTIFY wallpaperUrlChanged)

    // How light the desktop is on the whole, from nought to one: the picture,
    // or the plain colour where there is none. What a card that is light on a
    // light desktop and dark on a dark one goes by; the colour above is the
    // picture's liveliest, and says nothing of that.
    Q_PROPERTY(qreal backdropLightness READ backdropLightness NOTIFY backdropLightnessChanged)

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

    // True when the user has asked the system for less motion (on Windows,
    // "Animation effects" turned off). The view then keeps its changes to
    // plain fades: nothing drifts, sways, breathes or slides.
    Q_PROPERTY(bool reduceMotion READ reduceMotion NOTIFY reduceMotionChanged)

    // A colour taken from the album art of what is playing, or a fully
    // transparent one when there is none. Transparent rather than invalid,
    // because an invalid QColor still reports full alpha and reads as black
    // everywhere it is used. The style document decides whether to use it;
    // this only says what it is.
    Q_PROPERTY(QColor accentColor READ accentColor NOTIFY accentColorChanged)

    // The part of the screen the desktop leaves free, in the screen's own
    // pixels. A taskbar is not somewhere to draw, so anything that belongs
    // along the bottom belongs along the bottom of this.
    //
    // It starts as what this machine's screen says and can be set, which is
    // what a preview drawing somebody else's screen does.
    Q_PROPERTY(
        QRectF availableArea READ availableArea WRITE setAvailableArea NOTIFY availableAreaChanged)

    // The album art itself, as something a view can load, or an empty URL
    // when there is none. A file rather than a picture: the application may
    // be at the other end of a socket.
    Q_PROPERTY(QUrl artworkUrl READ artworkUrl NOTIFY artworkChanged)
    // The colours the cover is made of, lightest first. Empty without one.
    Q_PROPERTY(QVariantList artworkPalette READ artworkPalette NOTIFY artworkChanged)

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
    [[nodiscard]] qint64 trackDurationMs() const;

    [[nodiscard]] QStringList lines() const;
    [[nodiscard]] QVariantList lineTimes() const;
    [[nodiscard]] QVariantList lineWords() const;
    [[nodiscard]] QString plainText() const;
    [[nodiscard]] bool hasSyncedLyrics() const;
    [[nodiscard]] bool hasLyrics() const;

    [[nodiscard]] int activeLineIndex() const;

    [[nodiscard]] QVariantList activeWords() const;
    [[nodiscard]] qint64 activeLineStartMs() const;
    [[nodiscard]] qint64 activeLineEndMs() const;

    // Where the song is now.
    //
    // The position arrives when it jumps; this carries it forward with a
    // clock of its own while something is playing, so a view asks for it
    // once a frame and nothing is sent to say the obvious.
    [[nodiscard]] Q_INVOKABLE qint64 positionNowMs() const;

    // Where the words are now: the song, and however far ahead of it they are
    // shown. What a word's or a line's time is compared with.
    [[nodiscard]] Q_INVOKABLE qint64 wordsNowMs() const;

    // How much of the song has been played by now, from nothing to all of it,
    // by its own length. Where the player does not say how long it is, by
    // when its words are over; zero where nothing says.
    [[nodiscard]] Q_INVOKABLE qreal playedFractionNow() const;

    // How much of the current line has been sung by now, from nothing to all
    // of it, counted in characters so a long word fills as slowly as it is
    // sung. Zero when nothing says.
    [[nodiscard]] Q_INVOKABLE qreal sungFractionNow() const;

    // Which word of the current line is being sung now, or -1.
    [[nodiscard]] Q_INVOKABLE int sungWordNow() const;

    // Whose clock the position is carried forward on. The default is a
    // monotonic one of this object's own; a test hands over its own. The
    // clock must outlive this object.
    void setClock(core::IClock* clock);

    [[nodiscard]] bool isPlaying() const;
    [[nodiscard]] bool isPaused() const;

    [[nodiscard]] QString statusMessage() const;
    [[nodiscard]] QStringList statusTags() const;

    [[nodiscard]] bool lyricsVisible() const;
    [[nodiscard]] bool isConnected() const;

    [[nodiscard]] QUrl wallpaperUrl() const;
    void setWallpaperUrl(const QUrl& url);

    [[nodiscard]] QColor wallpaperColor() const;
    [[nodiscard]] qreal backdropLightness() const;

    [[nodiscard]] QColor desktopColor() const;
    void setDesktopColor(const QColor& color);

    [[nodiscard]] bool isDesktopVisible() const;
    [[nodiscard]] bool reduceMotion() const;

    // Holds that at one answer whatever the system says, so a preview tool
    // draws the same on every machine.
    void pinReduceMotion(bool reduce);

    [[nodiscard]] QColor accentColor() const;
    [[nodiscard]] QUrl artworkUrl() const;
    [[nodiscard]] QVariantList artworkPalette() const;

    [[nodiscard]] QRectF availableArea() const;
    void setAvailableArea(const QRectF& area);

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

    // Somebody said where the song is: a seek, or a player's word on it now
    // and then. Not sent as it runs.
    void positionTold();
    void statusChanged();
    void lyricsVisibleChanged();
    void connectedChanged();
    void wallpaperUrlChanged();
    void backdropLightnessChanged();
    void desktopColorChanged();
    void desktopVisibleChanged();
    void reduceMotionChanged();
    void accentColorChanged();
    void artworkChanged();
    void availableAreaChanged();
    void rhythmChanged();

private:
    void refreshEverything();
    void onLyricsChanged();
    void onPositionChanged();
    void rebuildActiveWords();

    [[nodiscard]] qint64 nowMs() const;

    state::ILyricsStateSource& m_source;
    style::StyleModel m_style;
    core::SilentRhythmSource m_silentRhythm;
    core::IRhythmSource* m_rhythm = nullptr;

    QStringList m_lines;
    QVariantList m_lineTimes;
    QVariantList m_lineWords;
    QString m_plainText;
    bool m_synced = false;

    // When the last of the words has been sung, or zero for lyrics that do
    // not say.
    qint64 m_wordsOverMs = 0;

    // The current line, timed. Worked out once per line rather than per
    // frame, because nothing about it changes in between.
    QList<core::SungWord> m_activeWords;
    QVariantList m_activeWordsForQml;
    qint64 m_activeLineStartMs = 0;
    qint64 m_activeLineEndMs = 0;

    // The last position anybody said, and when this side heard it.
    qint64 m_positionMs = 0;
    qint64 m_positionHeardAtMs = 0;

    core::MonotonicClock m_ownClock;
    core::IClock* m_clock = nullptr;

    QRectF m_availableArea;
    QUrl m_wallpaperUrl;

    // Counts the pictures, to tell apart two at the same address.
    quint64 m_artworkTurn = 0;
    // The cover's palette, read once for each picture the first time it
    // is asked for.
    mutable quint64 m_paletteTurn = 0;
    mutable QVariantList m_palette;
    QColor m_wallpaperColor = Qt::transparent;
    // Below nought with no picture.
    qreal m_wallpaperLightness = -1.0;
    QColor m_desktopColor = Qt::transparent;

    // Read from the system now and then: it sends no word when it changes
    // that reaches a view inside the desktop.
    void readReduceMotion();
    bool m_reduceMotion = false;
    QTimer* m_motionCheck = nullptr;
};

}  // namespace lw::view
