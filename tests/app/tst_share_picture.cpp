#include "app/chosen_key.h"
#include "app/settings.h"
#include "app/share_moment.h"
#include "app/share_picture.h"
#include "app/share_window.h"
#include "platform/i_global_hotkey.h"
#include "state/lyrics_state.h"
#include "state/lyrics_state_publisher.h"
#include "style/property_schema.h"
#include "style/style_document.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QKeySequence>
#include <QList>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWindow>

#include <memory>

using lw::app::ChosenKey;
using lw::app::Settings;
using lw::app::ShareMoment;
using lw::app::SharePicture;
using lw::app::ShareWindow;
using lw::core::LyricsDocument;
using lw::core::LyricsLine;
using lw::state::LyricsState;

namespace {

constexpr int kPatienceMs = 20000;

// A song standing at its second line, with a pause after the third.
[[nodiscard]] LyricsState playing() {
    LyricsState live;
    live.track.title = QStringLiteral("Placeholder Song");
    live.track.artist = QStringLiteral("The Placeholders");
    live.track.durationMs = 60000;
    live.document = LyricsDocument::synced({{1000, QStringLiteral("the first line"), {}},
                                            {9000, QStringLiteral("the second line"), {}},
                                            {18000, QStringLiteral("the third line"), {}},
                                            {27000, QString{}, {}},
                                            {36000, QStringLiteral("the last line"), {}}});
    live.activeLineIndex = 1;
    live.positionMs = 9200;
    return live;
}

[[nodiscard]] QJsonObject lookWith(const QString& card, const QString& words) {
    lw::style::StyleDocument look = lw::style::StyleDocument::defaults();
    const QString lyrics = QString::fromUtf8(lw::style::kLyricsLayerId);
    look.setValue(lyrics, QStringLiteral("cardStyle"), card);
    look.setValue(lyrics, QStringLiteral("lyricStyle"), words);
    return look.toJson();
}

// A key that can be had or not, and is pressed by the test.
class PretendKey final : public lw::platform::IGlobalHotkey {
public:
    bool setKey(const QKeySequence& key) override {
        held = key;
        return free;
    }

    QKeySequence held;
    bool free = true;
};

[[nodiscard]] bool near(const QColor& one, const QColor& other) {
    return qAbs(one.red() - other.red()) < 6 && qAbs(one.green() - other.green()) < 6 &&
           qAbs(one.blue() - other.blue()) < 6;
}

}  // namespace

// The picture made to be shared, from the moment of the song in it to the
// file it is put in. Drawn here without a graphics device, as it is on a
// computer that has none.
class TestSharePicture : public QObject {
    Q_OBJECT

private slots:
    void init();

    void holdsTheLineBeingSung();
    void goesFromLineToLineOverThePauses();
    void looksAtALineOnceItsWordsHaveCome();
    void givesWordsWithNoTimesAPlaceInTheSong();
    void hasANoteWhereThereAreNoWords();

    void isAsLargeAsItsShapeSays_data();
    void isAsLargeAsItsShapeSays();
    void holdsWhatItDrawsStill_data();
    void holdsWhatItDrawsStill();
    void saysWhatIsInIt();
    void drawsAnotherLineWhenAsked();
    void putsTheAlbumsColoursBehindACard();
    void saysWhenTheCoverIsSmall();
    void makesNothingWithoutASong();

    void copiesThePicture();
    void savesEachPictureInAFileOfItsOwn();
    void saysWhenItCannotBeSaved();
    void namesAFileAsAnyDesktopTakesIt_data();
    void namesAFileAsAnyDesktopTakesIt();

    void listensForTheKeyThatIsChosen();
    void letsTheKeyGoWhileAnotherIsChosen();
    void opensWithWhatIsOnAndClosesAgain();

private:
    QTemporaryDir m_directory;
    std::unique_ptr<Settings> m_settings;
};

void TestSharePicture::init() {
    QVERIFY(m_directory.isValid());
    m_settings = std::make_unique<Settings>();
}

void TestSharePicture::holdsTheLineBeingSung() {
    LyricsState live = playing();
    const ShareMoment moment(live);
    QVERIFY(moment.hasSong());
    QVERIFY(moment.hasLines());
    QCOMPARE(moment.text(), QStringLiteral("the second line"));
    QCOMPARE(moment.lineStartMs(), 9000);

    // Before the first line it is the first, and in a pause the one before.
    live.activeLineIndex = -1;
    QCOMPARE(ShareMoment(live).text(), QStringLiteral("the first line"));
    live.activeLineIndex = 3;
    QCOMPARE(ShareMoment(live).text(), QStringLiteral("the third line"));
}

void TestSharePicture::goesFromLineToLineOverThePauses() {
    ShareMoment moment(playing());
    QVERIFY(moment.step(1));
    QCOMPARE(moment.text(), QStringLiteral("the third line"));
    QVERIFY(moment.step(1));
    QCOMPARE(moment.text(), QStringLiteral("the last line"));

    QVERIFY(!moment.canStep(1));
    QVERIFY(!moment.step(1));
    QCOMPARE(moment.text(), QStringLiteral("the last line"));

    QVERIFY(moment.step(-1));
    QCOMPARE(moment.text(), QStringLiteral("the third line"));
}

void TestSharePicture::looksAtALineOnceItsWordsHaveCome() {
    LyricsState live = playing();
    live.document = LyricsDocument::synced(
        {{1000,
          QStringLiteral("one two three"),
          {{1000, 3000, QStringLiteral("one ")},
           {3000, 6000, QStringLiteral("two ")},
           {6000, 0, QStringLiteral("three")}}},
         {8000, QStringLiteral("the next line"), {}}});
    live.activeLineIndex = 0;

    const qint64 at = ShareMoment(live).state().positionMs;
    QVERIFY2(at > 6000 && at < 8000, qPrintable(QString::number(at)));

    // A line without them is looked at a little after it has begun, and one
    // that is soon over before the next one comes.
    ShareMoment plain(playing());
    QVERIFY(plain.state().positionMs > 9500 && plain.state().positionMs < 18000);
    live.document = LyricsDocument::synced(
        {{1000, QStringLiteral("quick"), {}}, {1500, QStringLiteral("and gone"), {}}});
    QVERIFY(ShareMoment(live).state().positionMs < 1500);
}

void TestSharePicture::givesWordsWithNoTimesAPlaceInTheSong() {
    LyricsState live = playing();
    live.document = LyricsDocument::plain(QStringLiteral("one\n\ntwo\nthree\nfour"));
    live.activeLineIndex = -1;
    live.positionMs = 31000;

    // A little past the middle of the song is the third of four lines or the
    // one before it, and every line can be chosen.
    ShareMoment moment(live);
    QVERIFY(moment.hasLines());
    QCOMPARE(moment.text(), QStringLiteral("two"));
    QVERIFY(moment.step(1));
    QCOMPARE(moment.text(), QStringLiteral("three"));
}

void TestSharePicture::hasANoteWhereThereAreNoWords() {
    LyricsState live = playing();
    live.document = {};
    live.activeLineIndex = -1;

    const ShareMoment moment(live);
    QVERIFY(moment.hasSong());
    QVERIFY(!moment.hasLines());
    QVERIFY(!moment.canStep(1) && !moment.canStep(-1));
    QCOMPARE(moment.state().document.lines().size(), 1);

    QVERIFY(!ShareMoment(LyricsState{}).hasSong());
}

void TestSharePicture::isAsLargeAsItsShapeSays_data() {
    QTest::addColumn<QString>("shape");
    QTest::addColumn<QSize>("size");

    QTest::newRow("square") << QStringLiteral("square") << QSize(2160, 2160);
    QTest::newRow("story") << QStringLiteral("story") << QSize(1440, 2560);
    QTest::newRow("wide") << QStringLiteral("wide") << QSize(2560, 1440);
}

void TestSharePicture::isAsLargeAsItsShapeSays() {
    QFETCH(QString, shape);
    QFETCH(QSize, size);

    m_settings->setShareShape(shape);
    LyricsState live = playing();
    live.style = lookWith(QStringLiteral("none"), QStringLiteral("list"));

    const QColor ground(40, 90, 140);
    SharePicture share(*m_settings);
    share.take(live, {}, ground, QSize(1920, 1080));
    QTRY_VERIFY_WITH_TIMEOUT(!share.isDrawing(), kPatienceMs);
    QVERIFY(!share.isBroken());

    const QImage picture = share.picture();
    QCOMPARE(share.pixels(), size);
    QCOMPARE(picture.size(), size);
    QCOMPARE(picture.devicePixelRatio(), 1.0);

    // Drawn from one corner to the other, whatever the display's own scale.
    const QPoint last(size.width() - 4, size.height() - 4);
    QVERIFY(near(picture.pixelColor(4, 4), ground));
    QVERIFY(near(picture.pixelColor(last), ground));

    // And with something on it, which is in the middle and not in a corner.
    int written = 0;
    for (int y = size.height() / 4; y < size.height() * 3 / 4; y += 4) {
        for (int x = size.width() / 4; x < size.width() * 3 / 4; x += 4) {
            written += near(picture.pixelColor(x, y), ground) ? 0 : 1;
        }
    }
    QVERIFY2(written > 200, qPrintable(QString::number(written)));
}

void TestSharePicture::holdsWhatItDrawsStill_data() {
    QTest::addColumn<QString>("card");
    QTest::addColumn<QString>("screen");
    QTest::newRow("a card") << QStringLiteral("polaroid") << QString{};
    QTest::newRow("a screen") << QStringLiteral("none") << QStringLiteral("titles");
}

// A look that has a line go by, or a card stand off in a corner, does neither for a
// picture, and has to be told that it is one.
void TestSharePicture::holdsWhatItDrawsStill() {
    QFETCH(QString, card);
    QFETCH(QString, screen);

    LyricsState live = playing();
    live.style = lookWith(card, QStringLiteral("list"));
    SharePicture share(*m_settings);
    share.take(live, {}, Qt::black, QSize(1920, 1080), screen);
    QTRY_VERIFY_WITH_TIMEOUT(!share.isDrawing(), kPatienceMs);
    QVERIFY(!share.isBroken());

    int told = 0;
    const QWindowList windows = QGuiApplication::allWindows();
    for (QWindow* window : windows) {
        auto* drawn = qobject_cast<QQuickWindow*>(window);
        const QList<QQuickItem*> views = drawn ? drawn->contentItem()->childItems() : QList<QQuickItem*>{};
        for (const QQuickItem* view : views) {
            told += view->property("posed").toBool() ? 1 : 0;
        }
    }
    QCOMPARE(told, 1);
}

void TestSharePicture::saysWhatIsInIt() {
    const QString none = QStringLiteral("none");
    const QString polaroid = QStringLiteral("polaroid");
    SharePicture share(*m_settings);
    const auto subject = [&](const QString& card, const QString& words, const QString& screen = {}) {
        LyricsState live = playing();
        live.style = lookWith(card, words);
        share.take(live, {}, Qt::black, QSize(1920, 1080), screen);
        return share.subject();
    };

    QCOMPARE(subject(polaroid, QStringLiteral("list")), QStringLiteral("card"));
    QCOMPARE(subject(polaroid, none), QStringLiteral("card"));
    QCOMPARE(subject(none, QStringLiteral("list")), QStringLiteral("words"));
    QVERIFY(share.hasLines());
    QCOMPARE(subject(polaroid, none, QStringLiteral("shadow")), QStringLiteral("screen"));

    // A theme alone has a song and no line of it to choose.
    QCOMPARE(subject(none, none), QStringLiteral("theme"));
    QVERIFY(share.hasSong());
    QVERIFY(!share.hasLines());
    QVERIFY(!share.canGoOn());
}

void TestSharePicture::drawsAnotherLineWhenAsked() {
    LyricsState live = playing();
    live.style = lookWith(QStringLiteral("none"), QStringLiteral("list"));
    SharePicture share(*m_settings);
    share.take(live, {}, Qt::black, QSize(1920, 1080));
    QTRY_VERIFY_WITH_TIMEOUT(!share.isDrawing(), kPatienceMs);
    const QImage before = share.picture();
    const int turn = share.turn();
    QVERIFY(turn > 0);

    share.stepLine(1);
    QCOMPARE(share.line(), QStringLiteral("the third line"));
    // The one before stays to be looked at until the next is there.
    QVERIFY(share.isDrawing());
    QCOMPARE(share.turn(), turn);
    QTRY_VERIFY_WITH_TIMEOUT(!share.isDrawing(), kPatienceMs);
    QCOMPARE(share.turn(), turn + 1);
    QVERIFY(share.picture() != before);

    share.stepLine(1);
    QVERIFY(!share.canGoOn());
    share.stepLine(1);
    QCOMPARE(share.line(), QStringLiteral("the last line"));
}

void TestSharePicture::putsTheAlbumsColoursBehindACard() {
    const QString cover = m_directory.filePath(QStringLiteral("cover.png"));
    QImage red(1200, 1200, QImage::Format_RGB32);
    red.fill(QColor(200, 30, 30));
    QVERIFY(red.save(cover));

    LyricsState live = playing();
    live.artworkPath = cover;
    live.style = lookWith(QStringLiteral("polaroid"), QStringLiteral("list"));

    // As it comes: what is on the user's own desktop is theirs to add.
    QCOMPARE(m_settings->shareBackdrop(), QStringLiteral("album"));
    SharePicture share(*m_settings);
    share.take(live, {}, QColor(20, 40, 200), QSize(1920, 1080));
    QTRY_VERIFY_WITH_TIMEOUT(!share.isDrawing(), kPatienceMs);
    QColor corner = share.picture().pixelColor(20, 20);
    QVERIFY2(corner.red() > corner.blue() * 2, qPrintable(corner.name()));

    // The file the cover came in may be another song's by then.
    QVERIFY(QFile::remove(cover));
    share.setBackdrop(QStringLiteral("wallpaper"));
    QCOMPARE(m_settings->shareBackdrop(), QStringLiteral("wallpaper"));
    QTRY_VERIFY_WITH_TIMEOUT(!share.isDrawing(), kPatienceMs);
    corner = share.picture().pixelColor(20, 20);
    QVERIFY2(near(corner, QColor(20, 40, 200)), qPrintable(corner.name()));

    share.setBackdrop(QStringLiteral("nothing there is"));
    QCOMPARE(share.backdrop(), QStringLiteral("wallpaper"));
}

void TestSharePicture::saysWhenTheCoverIsSmall() {
    const auto softAt = [&](int side) {
        const QString cover = m_directory.filePath(QStringLiteral("cover-%1.png").arg(side));
        QImage picture(side, side, QImage::Format_RGB32);
        picture.fill(Qt::darkGreen);
        picture.save(cover);
        LyricsState live = playing();
        live.artworkPath = cover;
        SharePicture share(*m_settings);
        share.take(live, {}, Qt::black, QSize(1920, 1080));
        return share.hasSoftCover();
    };
    QVERIFY(softAt(600));
    QVERIFY(!softAt(1200));

    // No cover at all is not a small one.
    SharePicture share(*m_settings);
    share.take(playing(), {}, Qt::black, QSize(1920, 1080));
    QVERIFY(!share.hasSoftCover());
}

void TestSharePicture::makesNothingWithoutASong() {
    SharePicture share(*m_settings);
    share.setFolder(m_directory.filePath(QStringLiteral("nothing")));
    share.take(LyricsState{}, {}, Qt::black, QSize(1920, 1080));
    QVERIFY(!share.hasSong());
    QVERIFY(!share.isDrawing());
    QCOMPARE(share.turn(), 0);

    share.copy();
    share.save();
    QCOMPARE(share.done(), QString{});
    QVERIFY(!QDir(m_directory.filePath(QStringLiteral("nothing"))).exists());
}

void TestSharePicture::copiesThePicture() {
    LyricsState live = playing();
    live.style = lookWith(QStringLiteral("none"), QStringLiteral("list"));
    SharePicture share(*m_settings);
    share.take(live, {}, QColor(40, 90, 140), QSize(1920, 1080));

    // Not before there is one.
    share.copy();
    QCOMPARE(share.done(), QString{});

    QTRY_VERIFY_WITH_TIMEOUT(!share.isDrawing(), kPatienceMs);
    share.copy();
    QCOMPARE(share.done(), QStringLiteral("copied"));
    QCOMPARE(QGuiApplication::clipboard()->image().size(), QSize(2160, 2160));

    // Another picture is not the one that was copied.
    share.stepLine(-1);
    QCOMPARE(share.done(), QString{});
}

void TestSharePicture::savesEachPictureInAFileOfItsOwn() {
    const QString folder = m_directory.filePath(QStringLiteral("saved/here"));
    LyricsState live = playing();
    live.style = lookWith(QStringLiteral("none"), QStringLiteral("list"));
    SharePicture share(*m_settings);
    share.setFolder(folder);
    share.take(live, {}, Qt::black, QSize(1920, 1080));
    QTRY_VERIFY_WITH_TIMEOUT(!share.isDrawing(), kPatienceMs);

    share.save();
    QCOMPARE(share.done(), QStringLiteral("saving"));
    QTRY_COMPARE_WITH_TIMEOUT(share.done(), QStringLiteral("saved"), kPatienceMs);
    QCOMPARE(share.savedAs(), folder + QStringLiteral("/The Placeholders - Placeholder Song.png"));
    QCOMPARE(QImage(share.savedAs()), share.picture());

    share.save();
    QTRY_COMPARE_WITH_TIMEOUT(share.done(), QStringLiteral("saved"), kPatienceMs);
    QCOMPARE(share.savedAs(), folder + QStringLiteral("/The Placeholders - Placeholder Song (2).png"));
    QCOMPARE(QDir(folder).entryList(QDir::Files).size(), 2);
}

void TestSharePicture::saysWhenItCannotBeSaved() {
    // A file where the folder would have to be.
    const QString inTheWay = m_directory.filePath(QStringLiteral("file"));
    QFile file(inTheWay);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();

    SharePicture share(*m_settings);
    share.setFolder(inTheWay + QStringLiteral("/folder"));
    share.take(playing(), {}, Qt::black, QSize(1920, 1080));
    QTRY_VERIFY_WITH_TIMEOUT(!share.isDrawing(), kPatienceMs);
    share.save();
    QCOMPARE(share.done(), QStringLiteral("unsaved"));
    QCOMPARE(share.savedAs(), QString{});
}

void TestSharePicture::namesAFileAsAnyDesktopTakesIt_data() {
    QTest::addColumn<QString>("artist");
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("name");

    QTest::newRow("plain") << "The Placeholders" << "Placeholder Song" << "The Placeholders - Placeholder Song";
    QTest::newRow("no artist") << " " << "Placeholder Song" << "Placeholder Song";
    QTest::newRow("signs") << "One/Two" << "What: \"this\"? <no> | *" << "One Two - What this no";
    QTest::newRow("dots at the end") << "" << "And so on..." << "And so on";
    QTest::newRow("only signs") << "" << "???" << "Lyrics";
    QTest::newRow("letters of any kind") << QStringLiteral("Işık") << QStringLiteral("Çağrı")
                                         << QStringLiteral("Işık - Çağrı");
}

void TestSharePicture::namesAFileAsAnyDesktopTakesIt() {
    QFETCH(QString, artist);
    QFETCH(QString, title);
    QFETCH(QString, name);

    QCOMPARE(SharePicture::fileNameFor(artist, title), name);
    QVERIFY(SharePicture::fileNameFor(artist, title.repeated(200)).size() <= 100);
}

void TestSharePicture::listensForTheKeyThatIsChosen() {
    auto listener = std::make_unique<PretendKey>();
    PretendKey* pretend = listener.get();
    ChosenKey key(std::move(listener));
    QVERIFY(key.canBeHeard());
    QVERIFY(!key.works());

    QSignalSpy told(&key, &ChosenKey::worksChanged);
    key.follow(QStringLiteral("Ctrl+F9"));
    QCOMPARE(pretend->held, QKeySequence(QStringLiteral("Ctrl+F9")));
    QVERIFY(key.works());
    QCOMPARE(told.count(), 1);

    // The same again is nothing new.
    key.follow(QStringLiteral("Ctrl+F9"));
    QCOMPARE(told.count(), 1);

    // Another application has this one.
    pretend->free = false;
    key.follow(QStringLiteral("F10"));
    QVERIFY(!key.works());

    pretend->free = true;
    key.follow(QString{});
    QVERIFY(pretend->held.isEmpty());
    QVERIFY(!key.works());

    QVERIFY(!ChosenKey(nullptr).canBeHeard());
}

void TestSharePicture::letsTheKeyGoWhileAnotherIsChosen() {
    auto listener = std::make_unique<PretendKey>();
    PretendKey* pretend = listener.get();
    ChosenKey key(std::move(listener));
    key.follow(QStringLiteral("F9"));

    key.setChoosing(true);
    QVERIFY(pretend->held.isEmpty());
    QVERIFY(!key.works());

    key.setChoosing(false);
    QCOMPARE(pretend->held, QKeySequence(QStringLiteral("F9")));
    QVERIFY(key.works());
}

void TestSharePicture::opensWithWhatIsOnAndClosesAgain() {
    lw::state::LyricsStatePublisher live;
    live.setStyle(lookWith(QStringLiteral("polaroid"), QStringLiteral("list")));

    auto listener = std::make_unique<PretendKey>();
    PretendKey* pretend = listener.get();
    ShareWindow window(live, *m_settings, std::move(listener));
    QCOMPARE(pretend->held, QKeySequence(m_settings->shareKey()));
    QVERIFY(!window.isOpen());

    // Pressed with nothing playing, it opens and says so.
    QSignalSpy opened(&window, &ShareWindow::openChanged);
    emit pretend->pressed();
    QVERIFY(window.isOpen());
    QCOMPARE(opened.count(), 1);
    QVERIFY(!window.picture()->hasSong());

    // Pressed again, what is on by then.
    const LyricsState song = playing();
    live.beginTrack(song.track);
    live.setLyrics(song.document);
    live.setActiveLineIndex(song.activeLineIndex);
    emit pretend->pressed();
    QCOMPARE(opened.count(), 1);
    QCOMPARE(window.picture()->subject(), QStringLiteral("card"));
    QCOMPARE(window.picture()->line(), QStringLiteral("the second line"));

    // The song going on leaves the picture alone.
    live.setActiveLineIndex(2);
    QCOMPARE(window.picture()->line(), QStringLiteral("the second line"));

    // With a full-screen screen on it is that, and asked for by name also
    // when it is not.
    window.setFullScreen(true);
    window.show();
    QCOMPARE(window.picture()->subject(), QStringLiteral("screen"));
    window.setFullScreen(false);
    window.show();
    QCOMPARE(window.picture()->subject(), QStringLiteral("card"));
    window.showScreen();
    QCOMPARE(window.picture()->subject(), QStringLiteral("screen"));

    window.close();
    QVERIFY(!window.isOpen());
    QCOMPARE(opened.count(), 2);

    // And once more, after everything of the first has gone.
    QTest::qWait(50);
    window.show();
    QVERIFY(window.isOpen());
    QTRY_VERIFY_WITH_TIMEOUT(!window.picture()->isDrawing(), kPatienceMs);
    QVERIFY(window.picture()->turn() > 0);
}

QTEST_MAIN(TestSharePicture)

#include "tst_share_picture.moc"
