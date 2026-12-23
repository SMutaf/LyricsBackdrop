#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QThreadPool>

#include <atomic>
#include <memory>

namespace lw::artwork {

// Album art bigger than the player hands over.
//
// A media session's thumbnail is small -- three hundred pixels across from
// the usual players -- which is fine for a corner of a taskbar flyout and
// soft as soon as a card or a full screen shows it. This makes a large one
// out of it, on this computer and out of the picture itself: nothing is asked
// of anybody, and it is always the cover of the song that is playing.
//
// Asked for another cover, it forgets the one before. The work goes on in the
// background, behind everything else the computer is doing, and the last few
// covers made are kept, so that an album played through, or a song gone back
// to, costs nothing.
class CoverEnlarger : public QObject {
    Q_OBJECT

public:
    explicit CoverEnlarger(QObject* parent = nullptr);
    ~CoverEnlarger() override;

    CoverEnlarger(const CoverEnlarger&) = delete;
    CoverEnlarger& operator=(const CoverEnlarger&) = delete;

    // The large one of a cover, if it was made not long ago; empty if not.
    [[nodiscard]] QByteArray made(const QByteArray& cover) const;

    // Makes it, and says so with ready. Nothing happens for a cover already
    // being worked on, and nothing is said of one that is large as it is or
    // is no picture.
    void enlarge(const QByteArray& cover);

    // The cover being worked on is not wanted any more.
    void stop();

signals:
    // Both as the bytes of a picture file: the cover asked about, and the
    // large one.
    void ready(const QByteArray& cover, const QByteArray& large);

private:
    struct Made {
        QByteArray name;
        QByteArray large;
    };

    void finished(const QByteArray& cover, const QByteArray& large);

    QList<Made> m_made;

    // What was asked for last, and what tells its thread to give up.
    QByteArray m_asked;
    std::shared_ptr<std::atomic<bool>> m_stop;

    QThreadPool m_pool;
};

}  // namespace lw::artwork
