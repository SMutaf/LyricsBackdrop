#pragma once

#include "app/picture_maker.h"
#include "app/share_moment.h"

#include <QColor>
#include <QImage>
#include <QObject>
#include <QSize>
#include <QString>
#include <QTemporaryDir>
#include <QUrl>

namespace lw::app {

class Settings;

// A picture of what is on, to be shared: which line of the song it has, what
// shape it is, and getting it to where it can be sent from.
//
// Nothing is sent anywhere from here. The picture is put on the clipboard or
// in a file, and what becomes of it is the user's business.
class SharePicture : public QObject {
    Q_OBJECT

    // What is in it: "card", "words" for the wallpaper with the words on it,
    // "theme" for one with none, or "screen" for a full-screen screen.
    Q_PROPERTY(QString subject READ subject NOTIFY changed)

    // The line in it, and whether there is another either way.
    Q_PROPERTY(bool hasSong READ hasSong NOTIFY changed)
    Q_PROPERTY(bool hasLines READ hasLines NOTIFY changed)
    Q_PROPERTY(QString line READ line NOTIFY changed)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY changed)
    Q_PROPERTY(bool canGoOn READ canGoOn NOTIFY changed)

    // Its shape, one of `shapes`, how many pixels that is, and what is behind
    // a card: "wallpaper" or "album".
    Q_PROPERTY(QStringList shapes READ shapes CONSTANT)
    Q_PROPERTY(QString shape READ shape WRITE setShape NOTIFY changed)
    Q_PROPERTY(QSize pixels READ pixels NOTIFY changed)
    Q_PROPERTY(QString backdrop READ backdrop WRITE setBackdrop NOTIFY changed)

    // Whether the cover came so small that it is seen in the picture.
    Q_PROPERTY(bool softCover READ hasSoftCover NOTIFY changed)

    // The picture as it is so far: a number that goes up with each new one,
    // nothing while there is none; whether another is on its way; and whether
    // none can be made.
    Q_PROPERTY(int turn READ turn NOTIFY pictureChanged)
    Q_PROPERTY(bool drawing READ isDrawing NOTIFY pictureChanged)
    Q_PROPERTY(bool broken READ isBroken NOTIFY pictureChanged)

    // What was last done with it: "copied", "saving", "saved" or "unsaved",
    // or nothing since it last changed. And the file it went into.
    Q_PROPERTY(QString done READ done NOTIFY doneChanged)
    Q_PROPERTY(QString savedAs READ savedAs NOTIFY doneChanged)

public:
    explicit SharePicture(Settings& settings, QObject* parent = nullptr);
    ~SharePicture() override;

    // Takes what is on now: the song and the look of it, what is behind it,
    // the size of the display it is on, and the full-screen screen that is
    // open, if one is.
    void take(const state::LyricsState& live,
              const QUrl& wallpaper,
              const QColor& desktopColor,
              const QSize& display,
              const QString& screen = {});

    // The cover of the song in it, where a larger one has come since.
    void takeCover(const state::LyricsState& live);

    [[nodiscard]] QString subject() const;
    [[nodiscard]] bool hasSong() const;
    [[nodiscard]] bool hasLines() const;
    [[nodiscard]] QString line() const;
    [[nodiscard]] bool canGoBack() const;
    [[nodiscard]] bool canGoOn() const;
    [[nodiscard]] static QStringList shapes();
    [[nodiscard]] QString shape() const;
    void setShape(const QString& shape);
    [[nodiscard]] QSize pixels() const;
    [[nodiscard]] QString backdrop() const;
    void setBackdrop(const QString& backdrop);
    [[nodiscard]] bool hasSoftCover() const;
    [[nodiscard]] int turn() const;
    [[nodiscard]] bool isDrawing() const;
    [[nodiscard]] bool isBroken() const;
    [[nodiscard]] QString done() const;
    [[nodiscard]] QString savedAs() const;

    [[nodiscard]] QImage picture() const;

    // Where the files go, which is a folder of its own among the user's
    // pictures unless it is told otherwise.
    void setFolder(const QString& folder);

    // A name for the file that every desktop takes.
    [[nodiscard]] static QString fileNameFor(const QString& artist, const QString& title);

    // To the next line, or the one before.
    Q_INVOKABLE void stepLine(int by);

    Q_INVOKABLE void copy();
    Q_INVOKABLE void save();
    Q_INVOKABLE void showSaved() const;

signals:
    void changed();
    void pictureChanged();
    void doneChanged();

private:
    void draw();
    void setDone(const QString& done, const QString& file = {});
    [[nodiscard]] QSize units() const;
    [[nodiscard]] bool onTheAlbum() const;
    void keepCover(const QString& path);

    Settings& m_settings;
    PictureMaker m_maker;
    ShareMoment m_moment;

    QUrl m_wallpaper;
    QColor m_desktopColor = Qt::transparent;
    QSize m_display;
    QString m_screen;
    QString m_subject;

    // The cover is copied: the file it is read from is written over by the
    // songs that follow, and the picture is still of this one.
    QTemporaryDir m_kept;
    QString m_cover;
    int m_covers = 0;
    int m_coverSide = 0;
    QUrl m_albumBackdrop;

    QImage m_picture;
    int m_turn = 0;
    bool m_broken = false;
    QString m_done;
    QString m_savedAs;
    QString m_folder;
};

}  // namespace lw::app
