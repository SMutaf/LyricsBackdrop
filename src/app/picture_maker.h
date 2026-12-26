#pragma once

#include "state/lyrics_state.h"

#include <QColor>
#include <QElapsedTimer>
#include <QImage>
#include <QObject>
#include <QSize>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

#include <memory>

namespace lw::app {

// Draws one moment of a song as a picture, out of sight and as large as asked.
//
// Not a photograph of the display. What the desktop is drawn with is laid out
// again for the picture's own shape and drawn at the picture's own fineness,
// so a card that takes up a few hundred pixels of a display is drawn in a few
// thousand here, with every letter and line of it as sharp. Nothing else that
// is on the display can get into it.
//
// It takes a moment: covers are read from files, and a theme has to have been
// moving for a while to look like itself. All of it is done a little at a
// time, so that the window waiting for the picture goes on answering.
class PictureMaker : public QObject {
    Q_OBJECT

public:
    // What is to be drawn.
    struct Scene {
        // The song, the line and the look, held still.
        state::LyricsState state;
        qint64 lineStartMs = 0;

        // What is behind it all.
        QUrl wallpaper;
        QColor desktopColor = Qt::transparent;

        // One of the full-screen screens instead of the wallpaper's look, and
        // what has been chosen about them.
        QString screen;
        QVariantMap screenOptions;

        // How large it is laid out, in the units a display's own pixels are,
        // and how many pixels of the picture go to one of them.
        QSize units;
        qreal ratio = 1.0;

        [[nodiscard]] QSize pixels() const;
    };

    explicit PictureMaker(QObject* parent = nullptr);
    ~PictureMaker() override;

    // Begins on a picture, in the place of the one being made if there is
    // one. Another line of the same scene is a good deal quicker than a scene
    // of another shape or look.
    void draw(const Scene& scene);

    [[nodiscard]] bool isDrawing() const;

signals:
    void drawn(const QImage& picture);

    // There is nothing here to draw with, or the look could not be loaded.
    void failed();

private:
    struct Stage;

    [[nodiscard]] bool build();
    [[nodiscard]] bool sameButForTheLine(const Scene& scene) const;
    void apply();
    void stepOn(int elapsedMs);
    void work();
    [[nodiscard]] bool stillLoading() const;
    QImage render(bool keep);
    void giveUp();

    Scene m_scene;
    std::unique_ptr<Stage> m_stage;
    QTimer m_working;

    // What is left of the time the scene is led up to the picture in, and how
    // long everything has had to settle.
    int m_leadMs = 0;
    int m_settleMs = 0;
    QElapsedTimer m_since;
};

}  // namespace lw::app
