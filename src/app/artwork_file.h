#pragma once

#include <QByteArray>
#include <QString>

namespace lw::app {

// The album art, as a file a view can open.
//
// The art arrives as bytes, and the view may be in another process: a picture
// cannot travel down the state stream without turning the whole thing into a
// pipe for megabytes of JPEG. So it is written where both sides can reach it
// and the path travels instead.
//
// Two names, used in turn. A view that loads pictures by name keeps the one
// it has when the name is the same, and album art changes behind the same
// name every song; alternating the two makes each new picture a new name
// without a directory filling up with them.
//
// The same bytes twice are the same picture: nothing is written and the path
// does not change, which matters because a media session hands over the same
// art every time it is read.
class ArtworkFile {
public:
    // Where the files go. The directory is made when something is first
    // written to it.
    explicit ArtworkFile(QString directory);

    // Writes the art and says where it is. Empty bytes mean no art: the
    // last file is forgotten and an empty path comes back, which is how a
    // view is told to draw nothing.
    QString put(const QByteArray& imageData);

    // Where the current art is, or empty when there is none.
    [[nodiscard]] QString path() const;

private:
    QString m_directory;

    QByteArray m_fingerprint;
    QString m_path;
    int m_turn = 0;
};

}  // namespace lw::app
