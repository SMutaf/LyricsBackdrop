#pragma once

#include "core/track_info.h"

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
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
// answers is plainly the same song, fetches its cover, as large as it is
// told the screen can show.
//
// The search has a shop for every country and each sells its own songs: one
// from Turkey is often not in the American shop at all, or only as a remix
// with another cover. So the shop of the country this machine is set to is
// asked first, and the American one where that has nothing from the album.
//
// Asked again for another song, it forgets the one before: only the song
// that is playing is wanted. Nothing found is not an error; the player's own
// picture simply stays.
class ArtworkLookup : public QObject {
    Q_OBJECT

public:
    // How many pixels across the cover is asked for, unless told otherwise,
    // and the most worth asking for: covers are handed in at that size, and
    // a larger one asked for comes back no larger.
    static constexpr int kSide = 1000;
    static constexpr int kMostSide = 3000;

    explicit ArtworkLookup(QObject* parent = nullptr);
    ~ArtworkLookup() override;

    ArtworkLookup(const ArtworkLookup&) = delete;
    ArtworkLookup& operator=(const ArtworkLookup&) = delete;

    // How large the covers looked for from now on should be: as many pixels
    // as the largest screen shows of one.
    void setSide(int pixels);
    [[nodiscard]] int side() const;

    // The shops to ask, in order, by the two letters of their country.
    void setShops(const QStringList& countries);
    [[nodiscard]] QStringList shops() const;

    // The shop of the country this machine is set to, and then the American.
    [[nodiscard]] static QStringList shopsHere();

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
    void search();
    void searched(QNetworkReply* reply);
    void fetch(const QUrl& cover);
    void fetched(QNetworkReply* reply);

    std::unique_ptr<QNetworkAccessManager> m_network;
    QPointer<QNetworkReply> m_reply;
    core::TrackInfo m_track;
    bool m_onAlbum = false;

    int m_side = kSide;
    QStringList m_shops = shopsHere();

    // Which shop is being asked, and what an earlier one had to offer: the
    // right song on another record, kept in case none does better.
    qsizetype m_shop = 0;
    QUrl m_secondBest;
};

}  // namespace lw::lyrics
