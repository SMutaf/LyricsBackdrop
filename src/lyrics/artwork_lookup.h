#pragma once

#include "core/track_info.h"

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QUrl>

#include <memory>

class QNetworkAccessManager;
class QNetworkReply;

namespace lw::lyrics {

// Album art bigger than the player hands over.
//
// A media session's thumbnail is small -- three hundred pixels across from
// the usual players -- which is fine for a corner of a taskbar flyout and
// soft as soon as a card shows it at the size of a hand. This asks the
// iTunes search for the song by its name and singer and, when one of the
// answers is plainly the same song, fetches its cover at a thousand pixels.
//
// Asked again for another song, it forgets the one before: only the song
// that is playing is wanted. Nothing found is not an error; the player's own
// picture simply stays.
class ArtworkLookup : public QObject {
    Q_OBJECT

public:
    // How many pixels across the cover is asked for.
    static constexpr int kSide = 1000;

    explicit ArtworkLookup(QObject* parent = nullptr);
    ~ArtworkLookup() override;

    ArtworkLookup(const ArtworkLookup&) = delete;
    ArtworkLookup& operator=(const ArtworkLookup&) = delete;

    // Looks for this song's cover; an empty track stops looking.
    void find(const core::TrackInfo& track);

    // The cover to fetch, from an answer of the iTunes search for a song:
    // the first result that is plainly this song by this singer, with its
    // picture asked for at the given size. Empty when none is.
    //
    // A song is often out on several records -- the album, a single, a
    // collection of remixes -- each with its own cover. Given the album the
    // player names, a result from that album is taken before any other, and
    // onAlbum says whether the one taken was.
    [[nodiscard]] static QUrl coverFrom(const QByteArray& answer,
                                        const QString& title,
                                        const QString& artist,
                                        int side = kSide,
                                        const QString& album = {},
                                        bool* onAlbum = nullptr);

signals:
    // The cover of the song looked for, as the bytes of the picture, and
    // whether it is the cover of the album the player named.
    void found(const core::TrackInfo& track, const QByteArray& image, bool onAlbum);

private:
    void stop();
    void searched(QNetworkReply* reply);
    void fetched(QNetworkReply* reply);

    std::unique_ptr<QNetworkAccessManager> m_network;
    QPointer<QNetworkReply> m_reply;
    core::TrackInfo m_track;
    bool m_onAlbum = false;
};

}  // namespace lw::lyrics
