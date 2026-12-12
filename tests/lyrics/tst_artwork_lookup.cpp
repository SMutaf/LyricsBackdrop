#include "lyrics/artwork_lookup.h"

#include <QTest>

using lw::lyrics::ArtworkLookup;

class TestArtworkLookup : public QObject {
    Q_OBJECT

private slots:
    void asksForTheCoverAtTheSizeWanted();
    void takesTheFirstAnswerThatIsThisSong();
    void toleratesAnEditionInTheTitle();
    void takesNothingBySomeoneElse();
    void takesNothingFromNothing();
    void prefersTheAlbumThePlayerNames();
    void saysWhenNoAnswerIsFromTheAlbum();
};

namespace {

QByteArray answer(const QByteArray& results) {
    return QByteArrayLiteral("{\"resultCount\":2,\"results\":[") + results + "]}";
}

QByteArray song(const char* artist, const char* title, const char* art) {
    return QByteArrayLiteral("{\"artistName\":\"") + artist + "\",\"trackName\":\"" + title
           + "\",\"artworkUrl100\":\"" + art + "\"}";
}

QByteArray songOn(const char* artist, const char* title, const char* album, const char* art) {
    return QByteArrayLiteral("{\"artistName\":\"") + artist + "\",\"trackName\":\"" + title
           + "\",\"collectionName\":\"" + album + "\",\"artworkUrl100\":\"" + art + "\"}";
}

}  // namespace

void TestArtworkLookup::asksForTheCoverAtTheSizeWanted() {
    const QUrl url = ArtworkLookup::coverFrom(
        answer(song("Nothing More", "God Went North",
                    "https://is1-ssl.mzstatic.com/image/thumb/a/b/100x100bb.jpg")),
        QStringLiteral("God Went North"), QStringLiteral("Nothing More"));

    QCOMPARE(url, QUrl(QStringLiteral("https://is1-ssl.mzstatic.com/image/thumb/a/b/1000x1000bb.jpg")));
}

void TestArtworkLookup::takesTheFirstAnswerThatIsThisSong() {
    const QUrl url = ArtworkLookup::coverFrom(
        answer(song("Someone Else", "God Went North", "https://x.example/other/100x100bb.jpg") + ","
               + song("Nothing More", "God Went North", "https://x.example/right/100x100bb.jpg")),
        QStringLiteral("God Went North"), QStringLiteral("Nothing More"));

    QCOMPARE(url, QUrl(QStringLiteral("https://x.example/right/1000x1000bb.jpg")));
}

void TestArtworkLookup::toleratesAnEditionInTheTitle() {
    const QUrl url = ArtworkLookup::coverFrom(
        answer(song("Jay Ray", "Holding On (Remastered)", "https://x.example/a/100x100bb.jpg")),
        QStringLiteral("Holding On"), QStringLiteral("Jay Ray"));

    QVERIFY(!url.isEmpty());
}

void TestArtworkLookup::takesNothingBySomeoneElse() {
    const QUrl url = ArtworkLookup::coverFrom(
        answer(song("A Cover Band", "Holding On", "https://x.example/a/100x100bb.jpg")),
        QStringLiteral("Holding On"), QStringLiteral("Jay Ray"));

    QVERIFY(url.isEmpty());
}

void TestArtworkLookup::takesNothingFromNothing() {
    QVERIFY(ArtworkLookup::coverFrom({}, QStringLiteral("a"), QStringLiteral("b")).isEmpty());
    QVERIFY(ArtworkLookup::coverFrom(QByteArrayLiteral("not json"), QStringLiteral("a"),
                                     QStringLiteral("b"))
                .isEmpty());
}

void TestArtworkLookup::prefersTheAlbumThePlayerNames() {
    bool onAlbum = false;
    const QUrl url = ArtworkLookup::coverFrom(
        answer(songOn("Jay Ray", "Holding On", "Holding On (Remixed) - Single",
                      "https://x.example/remix/100x100bb.jpg")
               + "," + songOn("Jay Ray", "Holding On", "Long Way Round",
                              "https://x.example/album/100x100bb.jpg")),
        QStringLiteral("Holding On"), QStringLiteral("Jay Ray"), ArtworkLookup::kSide,
        QStringLiteral("Long Way Round"), &onAlbum);

    QCOMPARE(url, QUrl(QStringLiteral("https://x.example/album/1000x1000bb.jpg")));
    QVERIFY(onAlbum);
}

void TestArtworkLookup::saysWhenNoAnswerIsFromTheAlbum() {
    bool onAlbum = true;
    const QUrl url = ArtworkLookup::coverFrom(
        answer(songOn("Jay Ray", "Holding On", "Holding On - Single",
                      "https://x.example/single/100x100bb.jpg")),
        QStringLiteral("Holding On"), QStringLiteral("Jay Ray"), ArtworkLookup::kSide,
        QStringLiteral("Long Way Round"), &onAlbum);

    QCOMPARE(url, QUrl(QStringLiteral("https://x.example/single/1000x1000bb.jpg")));
    QVERIFY(!onAlbum);
}

QTEST_GUILESS_MAIN(TestArtworkLookup)
#include "tst_artwork_lookup.moc"
