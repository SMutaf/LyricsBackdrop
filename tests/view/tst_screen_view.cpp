#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/track_info.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

#include <QColor>
#include <QImage>
#include <QList>
#include <QMetaObject>
#include <QObject>
#include <QQuickItem>
#include <QQuickView>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QUrl>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QVector2D>
#include <QtMath>

#include <cstdlib>
#include <memory>
#include <utility>

namespace {

QStringList g_complaints;

void collect(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    Q_UNUSED(context)

    if (type == QtWarningMsg && message.contains(QLatin1String("qrc:/lw/"))) {
        g_complaints.append(message);
    }
}

// Invented lines, never anybody's lyrics: one with the letters Turkish has two
// of, one far longer than a line should be, one of a single word.
[[nodiscard]] lw::core::LyricsDocument placeholderSong() {
    return lw::core::LyricsDocument::synced({
        {3000, QStringLiteral("First line of the placeholder song")},
        {6000, QStringLiteral("Işıkları açık bıraktım")},
        {9000,
         QStringLiteral("A line that goes on for a good while longer than any line in a song has "
                        "a right to, and then goes on a little more all the same")},
        {12000, QStringLiteral("Alone")},
        // Nobody sings from here.
        {15000, QString{}},
        {30000, QStringLiteral("Last line")},
    });
}

// By what is drawn inside what, since what a repeater makes has no other parent.
[[nodiscard]] QList<QQuickItem*> itemsNamed(QQuickItem* from, const QString& name) {
    QList<QQuickItem*> found;
    const QList<QQuickItem*> children = from->childItems();
    for (QQuickItem* child : children) {
        if (child->objectName() == name) {
            found.append(child);
        }
        found.append(itemsNamed(child, name));
    }
    return found;
}

}  // namespace

// The full-screen screens: that every one of them draws every kind of line
// without a word of complaint, and the order of lines and silences they go by.
class TestScreenView : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void drawsTheWholeSong_data();
    void drawsTheWholeSong();

    void putsSilencesBetweenTheLines();
    void showsOnlyTheNameForLyricsWithNoTiming();
    void makesTheNextLineReadyOnceTheLastHasSettled();
    void keepsToTheLineThroughASmallCorrection();
    void showsLinesLaterWhenAskedTo();

    void standsStillHoweverLoudItIs_data();
    void standsStillHoweverLoudItIs();
    void breaksOnlyTheWaterWithTheMusic();
    void turnsTheRingsWithoutGrowingThem();

    void drawsInTheColoursChosen_data();
    void drawsInTheColoursChosen();
    void givesWayToAScreenWithoutColours_data();
    void givesWayToAScreenWithoutColours();
    void changesTheColoursOverWithEveryLineOrNot_data();
    void changesTheColoursOverWithEveryLineOrNot();
    void stepsDownWithTheDrumButNeverTooOften();
    void fillsTheScreenWithALineOfAnyLength();
    void waitsForItsWholeSize();
    void findsRoomOnTheBoardForEveryLine_data();
    void findsRoomOnTheBoardForEveryLine();

private:
    void show(const QString& look);
    void goTo(qint64 positionMs);
    // The screen as it is in the middle of the second line, in silence or with
    // everything at its loudest.
    [[nodiscard]] QImage drawn(bool loud);
    void holdStill(const QString& look);
    // The colour of the ground in the upper left corner, that far into the song.
    [[nodiscard]] QColor corner(qint64 positionMs);
    [[nodiscard]] QObject* song() const;
    [[nodiscard]] QVariantMap turn(int index) const;

    std::unique_ptr<lw::state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<lw::state::InProcessStateSource> m_source;
    std::unique_ptr<lw::view::LyricsViewModel> m_model;
    std::unique_ptr<QQuickView> m_view;
};

void TestScreenView::initTestCase() {
    lw::view::registerQmlTypes();
}

void TestScreenView::init() {
    g_complaints.clear();
    qInstallMessageHandler(collect);

    m_publisher = std::make_unique<lw::state::LyricsStatePublisher>();
    m_source = std::make_unique<lw::state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<lw::view::LyricsViewModel>(*m_source);

    lw::core::TrackInfo track;
    track.title = QStringLiteral("Placeholder Song");
    track.artist = QStringLiteral("Placeholder Artist");
    track.durationMs = 40000;
    m_publisher->beginTrack(track);
    m_publisher->setLyrics(placeholderSong());
    // Stood still, so that the song is exactly where it is put.
    m_publisher->setPlaybackState(lw::core::PlaybackState::Paused);
}

void TestScreenView::cleanup() {
    m_view.reset();
    m_model.reset();
    m_source.reset();
    m_publisher.reset();
    qInstallMessageHandler(nullptr);
}

void TestScreenView::show(const QString& look) {
    m_view = std::make_unique<QQuickView>();
    m_view->setResizeMode(QQuickView::SizeRootObjectToView);
    m_view->resize(960, 540);
    m_view->setInitialProperties({{QStringLiteral("lyrics"), QVariant::fromValue(m_model.get())},
                                  {QStringLiteral("look"), look}});
    m_view->setSource(QUrl(QStringLiteral("qrc:/lw/view/ScreenView.qml")));
    QVERIFY(m_view->rootObject() != nullptr);
    m_view->show();
}

void TestScreenView::goTo(qint64 positionMs) {
    m_publisher->setPositionMs(positionMs);
    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());
}

QObject* TestScreenView::song() const {
    return m_view->rootObject()->property("song").value<QObject*>();
}

QVariantMap TestScreenView::turn(int index) const {
    return song()->property("turns").toList().value(index).toMap();
}

void TestScreenView::drawsTheWholeSong_data() {
    QTest::addColumn<QString>("look");

    for (const char* look : {"belt", "gatefold", "shadow", "cue", "bars", "arcs", "side", "halves",
                             "flap", "desk", "cover", "ink", "night", "horizon", "stripes",
                             "eclipse", "pool", "reed", "sky", "pull", "label", "blocks", "copy",
                             "spray", "chant"}) {
        QTest::newRow(look) << QString::fromLatin1(look);
    }
}

void TestScreenView::drawsTheWholeSong() {
    QFETCH(QString, look);

    show(look);

    auto* screen = m_view->rootObject()->findChild<QQuickItem*>(QStringLiteral("screen"));
    QVERIFY(screen != nullptr);
    QVERIFY(screen->property("item").value<QObject*>() != nullptr);

    // Before the first line, on each of them, as one goes and the next comes,
    // through the silence, back again and past the end.
    for (const qint64 at : {0, 2700, 3100, 5000, 5900, 6050, 7500, 9500, 11950, 12100, 14000, 15500,
                            24000, 29900, 30500, 6500, 39000}) {
        goTo(at);
    }

    // Another song with no timing, one with nothing found, and nothing at all.
    m_publisher->setLyrics(lw::core::LyricsDocument::plain(QStringLiteral("Words\nwith no times")));
    goTo(1000);
    m_publisher->setLyrics(lw::core::LyricsDocument{});
    goTo(2000);
    m_publisher->beginTrack({});
    goTo(0);

    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::putsSilencesBetweenTheLines() {
    show(QStringLiteral("belt"));

    const QVariantList turns = song()->property("turns").toList();

    // The start, four lines, the silence the file names, and the last line
    // with the silence after it.
    QCOMPARE(turns.size(), 8);
    QVERIFY(turn(0).value(QStringLiteral("rest")).toBool());
    QCOMPARE(turn(0).value(QStringLiteral("end")).toDouble(), 3.0);

    QCOMPARE(turn(1).value(QStringLiteral("text")).toString(),
             QStringLiteral("First line of the placeholder song"));
    QCOMPARE(turn(1).value(QStringLiteral("t")).toDouble(), 3.0);
    QCOMPARE(turn(1).value(QStringLiteral("end")).toDouble(), 6.0);

    // A line does not stand through a silence: it goes where the file says
    // the singing stops.
    QCOMPARE(turn(4).value(QStringLiteral("text")).toString(), QStringLiteral("Alone"));
    QCOMPARE(turn(4).value(QStringLiteral("end")).toDouble(), 15.0);
    QVERIFY(turn(5).value(QStringLiteral("rest")).toBool());
    QCOMPARE(turn(5).value(QStringLiteral("end")).toDouble(), 30.0);
    QVERIFY(turn(7).value(QStringLiteral("rest")).toBool());
}

void TestScreenView::showsOnlyTheNameForLyricsWithNoTiming() {
    m_publisher->setLyrics(lw::core::LyricsDocument::plain(QStringLiteral("Words\nwith no times")));
    show(QStringLiteral("gatefold"));

    QCOMPARE(song()->property("turns").toList().size(), 1);
    QCOMPARE(song()->property("restText").toString(), QStringLiteral("Placeholder Song"));

    // And with no song, the time rather than an empty screen.
    m_publisher->beginTrack({});
    QVERIFY(song()->property("restText").toString().contains(QLatin1Char(':')));
}

void TestScreenView::makesTheNextLineReadyOnceTheLastHasSettled() {
    show(QStringLiteral("gatefold"));

    // Just begun: the line before is still on its way out.
    goTo(6100);
    QCOMPARE(song()->property("evenTurn").toInt(), 2);
    QCOMPARE(song()->property("oddTurn").toInt(), 1);

    // Settled: the next one is made while nothing moves.
    goTo(8000);
    QCOMPARE(song()->property("evenTurn").toInt(), 2);
    QCOMPARE(song()->property("oddTurn").toInt(), 3);
}

void TestScreenView::keepsToTheLineThroughASmallCorrection() {
    show(QStringLiteral("gatefold"));

    goTo(6050);
    const int line = song()->property("k").toInt();
    QCOMPARE(line, 2);

    // A player putting itself right by a moment is not the line before.
    goTo(5700);
    QCOMPARE(song()->property("k").toInt(), line);

    // Going back in the song is.
    goTo(4000);
    QCOMPARE(song()->property("k").toInt(), 1);
}

void TestScreenView::showsLinesLaterWhenAskedTo() {
    show(QStringLiteral("gatefold"));
    m_view->rootObject()->setProperty("offsetMs", 2000);

    goTo(4000);
    QCOMPARE(song()->property("k").toInt(), 0);
    goTo(5500);
    QCOMPARE(song()->property("k").toInt(), 1);
}

// So that two pictures of it can differ by the sound alone.
void TestScreenView::holdStill(const QString& look) {
    show(look);
    m_view->rootObject()->setProperty("running", false);
    m_view->rootObject()->setProperty(
        "pinnedTime", QVariantMap{{QStringLiteral("h"), 18}, {QStringLiteral("m"), 42}});
    QVERIFY(QMetaObject::invokeMethod(song(), "tick"));

    auto* screen = m_view->rootObject()->findChild<QQuickItem*>(QStringLiteral("screen"));
    QVERIFY(screen != nullptr);
    QTRY_COMPARE(screen->opacity(), 1.0);
    m_publisher->setPositionMs(7500);
}

QImage TestScreenView::drawn(bool loud) {
    song()->setProperty("kick", loud ? 1.0 : 0.0);
    song()->setProperty("bands", QVariantList(32, loud ? 1.0 : 0.0));
    song()->setProperty("stir", song()->property("stir").toInt() + 1);
    return m_view->grabWindow();
}

void TestScreenView::standsStillHoweverLoudItIs_data() {
    QTest::addColumn<QString>("look");

    for (const char* look : {"belt", "gatefold", "cue", "side", "desk", "cover", "ink", "stripes",
                             "eclipse", "pool", "reed", "sky", "pull", "label", "blocks", "copy",
                             "spray"}) {
        QTest::newRow(look) << QString::fromLatin1(look);
    }
}

void TestScreenView::standsStillHoweverLoudItIs() {
    QFETCH(QString, look);

    holdStill(look);
    const QImage quiet = drawn(false);
    QVERIFY(!quiet.isNull());
    QCOMPARE(drawn(true), quiet);
}

void TestScreenView::breaksOnlyTheWaterWithTheMusic() {
    holdStill(QStringLiteral("horizon"));
    const QImage quiet = drawn(false);
    const QImage loud = drawn(true);

    // The sun, the sky, the time and the line are all above the horizon.
    const int sea = qFloor(quiet.height() * 0.7);
    const QRect sky(0, 0, quiet.width(), sea);
    const QRect water(0, sea, quiet.width(), quiet.height() - sea);
    QCOMPARE(loud.copy(sky), quiet.copy(sky));
    QVERIFY(loud.copy(water) != quiet.copy(water));
}

void TestScreenView::turnsTheRingsWithoutGrowingThem() {
    holdStill(QStringLiteral("arcs"));
    auto* screen = m_view->rootObject()->findChild<QQuickItem*>(QStringLiteral("screen"));
    auto* arcs = screen->property("item").value<QObject*>();
    if (!arcs->inherits("QQuickItem") || arcs->metaObject()->indexOfMethod("spin(QVariant)") < 0) {
        QSKIP("No graphics card to draw the rings with.");
    }

    const auto ring = [arcs](int index) {
        QVariant at;
        QMetaObject::invokeMethod(arcs, "ring", Q_RETURN_ARG(QVariant, at),
                                  Q_ARG(QVariant, QVariant(index)));
        return at.value<QVector2D>();
    };
    const auto spin = [arcs] {
        QMetaObject::invokeMethod(arcs, "spin", Q_ARG(QVariant, QVariant(0.1)));
    };

    QList<QVector2D> before;
    (void)drawn(false);
    for (int i = 0; i < 6; ++i) {
        before.append(ring(i));
        QVERIFY(before[i].y() > 1.0F);
    }

    // Silence leaves them where they are.
    spin();
    for (int i = 0; i < 6; ++i) {
        QCOMPARE(ring(i), before[i]);
    }

    (void)drawn(true);
    spin();
    for (int i = 0; i < 6; ++i) {
        QVERIFY(ring(i).x() != before[i].x());
        QCOMPARE(ring(i).y(), before[i].y());
    }
}

// What a screen has a choice of is given to it by its own name, and what is not
// chosen stays as the screen has it.
QColor TestScreenView::corner(qint64 positionMs) {
    m_publisher->setPositionMs(positionMs);
    return m_view->grabWindow().pixelColor(3, 3);
}

void TestScreenView::drawsInTheColoursChosen_data() {
    QTest::addColumn<QString>("look");
    QTest::newRow("blocks") << QStringLiteral("blocks");
    QTest::newRow("chant") << QStringLiteral("chant");
}

void TestScreenView::drawsInTheColoursChosen() {
    QFETCH(QString, look);

    const QString lyrics = QStringLiteral("#ffd21f");
    const QString background = QStringLiteral("#1747e0");
    const auto choose = [this](const QString& name, const QVariantMap& options) {
        m_view->rootObject()->setProperty("options", QVariantMap{{name, options}});
    };

    holdStill(look);
    if (look == QStringLiteral("chant")) {
        // Not the row that is filled in.
        auto* chant = m_view->rootObject()
                          ->findChild<QQuickItem*>(QStringLiteral("screen"))
                          ->property("item")
                          .value<QObject*>();
        QVERIFY(chant->setProperty("steps", 1));
    }
    QCOMPARE(corner(7500), QColor(QStringLiteral("#e2000f")));

    // Another one's choice is not this one's.
    choose(QStringLiteral("belt"), {{QStringLiteral("background"), background}});
    QCOMPARE(corner(7500), QColor(QStringLiteral("#e2000f")));

    choose(look, {{QStringLiteral("background"), background}});
    QCOMPARE(corner(7500), QColor(background));

    // Nothing is drawn in any colour but the two, or on the way from one to the
    // other. A row now and then comes out one step in 255 from what was asked,
    // which nobody can see.
    const auto near = [](const QColor& one, const QColor& other) {
        return std::abs(one.red() - other.red()) <= 2 && std::abs(one.green() - other.green()) <= 2
            && std::abs(one.blue() - other.blue()) <= 2;
    };
    choose(look, {{QStringLiteral("lyrics"), lyrics}, {QStringLiteral("background"), background}});
    const QImage drawn = m_view->grabWindow();
    int inLyrics = 0;
    int inBackground = 0;
    for (int y = 0; y < drawn.height(); y += 3) {
        for (int x = 0; x < drawn.width(); x += 3) {
            const QColor at = drawn.pixelColor(x, y);
            inLyrics += near(at, QColor(lyrics)) ? 1 : 0;
            inBackground += near(at, QColor(background)) ? 1 : 0;
        }
    }
    const int all = ((drawn.width() + 2) / 3) * ((drawn.height() + 2) / 3);
    QVERIFY2(inLyrics > all / 10, qPrintable(QString::number(inLyrics)));
    QVERIFY2(inBackground > all / 10, qPrintable(QString::number(inBackground)));
    QVERIFY2(inLyrics + inBackground > all * 8 / 10, qPrintable(QString::number(inLyrics + inBackground)));
}

void TestScreenView::givesWayToAScreenWithoutColours_data() {
    drawsInTheColoursChosen_data();
}

// The one before is still there for a moment as the next takes over, and must not
// be left asking for a colour that nobody gives it.
void TestScreenView::givesWayToAScreenWithoutColours() {
    QFETCH(QString, look);

    show(look);
    goTo(7500);
    m_view->rootObject()->setProperty("look", QStringLiteral("belt"));
    goTo(7500);

    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::changesTheColoursOverWithEveryLineOrNot_data() {
    drawsInTheColoursChosen_data();
}

void TestScreenView::changesTheColoursOverWithEveryLineOrNot() {
    QFETCH(QString, look);

    holdStill(look);
    if (look == QStringLiteral("chant")) {
        auto* chant = m_view->rootObject()
                          ->findChild<QQuickItem*>(QStringLiteral("screen"))
                          ->property("item")
                          .value<QObject*>();
        QVERIFY(chant->setProperty("steps", 1));
    }

    const QColor first = corner(5000);
    QVERIFY(corner(7500) != first);
    QCOMPARE(corner(11000), first);

    m_view->rootObject()->setProperty(
        "options", QVariantMap{{look, QVariantMap{{QStringLiteral("swap"), false}}}});
    const QColor always(QStringLiteral("#e2000f"));
    QCOMPARE(corner(5000), always);
    QCOMPARE(corner(7500), always);
    QCOMPARE(corner(11000), always);
}

void TestScreenView::stepsDownWithTheDrumButNeverTooOften() {
    holdStill(QStringLiteral("chant"));
    auto* chant = m_view->rootObject()
                      ->findChild<QQuickItem*>(QStringLiteral("screen"))
                      ->property("item")
                      .value<QObject*>();
    // Where the song is, in seconds, and a drum that dies away at once.
    const auto hit = [&](qreal at) {
        song()->setProperty("t", at);
        song()->setProperty("kick", 0.9);
        song()->setProperty("kick", 0.05);
    };

    const int before = chant->property("steps").toInt();
    hit(7.0);
    QCOMPARE(chant->property("steps").toInt(), before + 1);
    // Faster than anybody drums, and as fast as is a danger to some people.
    hit(7.1);
    hit(7.2);
    QCOMPARE(chant->property("steps").toInt(), before + 1);
    hit(7.5);
    QCOMPARE(chant->property("steps").toInt(), before + 2);

    // A drum that does not die away is still one drum.
    hit(8.2);
    QCOMPARE(chant->property("steps").toInt(), before + 3);
    song()->setProperty("t", 9.0);
    song()->setProperty("kick", 0.6);
    song()->setProperty("t", 9.8);
    song()->setProperty("kick", 0.5);
    song()->setProperty("kick", 0.62);
    QCOMPARE(chant->property("steps").toInt(), before + 4);
}

// A window has its width before its height as it opens. Laid out in between, the
// stage was a hundred displays wide, and a board as wide as that took seconds.
void TestScreenView::waitsForItsWholeSize() {
    show(QStringLiteral("flap"));
    QQuickItem* root = m_view->rootObject();

    for (const QSizeF size : {QSizeF(0, 0), QSizeF(1920, 0), QSizeF(0, 1080)}) {
        root->setSize(size);
        QCOMPARE(song()->property("wide").toReal(), 1920.0);
        QCOMPARE(song()->property("high").toReal(), 1080.0);
        QCOMPARE(song()->property("pixel").toReal(), 1.0);
    }

    root->setSize(QSizeF(3440, 1440));
    QCOMPARE(song()->property("wide").toReal(), 2580.0);
    QCOMPARE(song()->property("high").toReal(), 1080.0);
    root->setSize(QSizeF(1080, 1920));
    QCOMPARE(song()->property("wide").toReal(), 1920.0);
    QVERIFY(qAbs(song()->property("high").toReal() - 3413.333) < 0.01);
}

void TestScreenView::findsRoomOnTheBoardForEveryLine_data() {
    QTest::addColumn<QSize>("size");
    QTest::newRow("wide") << QSize(960, 540);
    QTest::newRow("wider") << QSize(1290, 540);
    QTest::newRow("square") << QSize(800, 600);
    QTest::newRow("upright") << QSize(540, 960);
    QTest::newRow("a card") << QSize(240, 135);
}

// Every letter of every line stands on the board, in order and whole words to a
// row, however long the line is. Only a word longer than a row may be broken.
void TestScreenView::findsRoomOnTheBoardForEveryLine() {
    QFETCH(QSize, size);

    const QStringList lines{
        QStringLiteral("Ah"),
        QStringLiteral("Işıkları açık bıraktım, döneceğini bilerek"),
        QStringLiteral("I would have waited on the corner until the morning came around again for you "
                       "and every single one of the lights along the river"),
        QStringLiteral("Muvaffakiyetsizleştiricileştiriveremeyebileceklerimizdenmişsinizcesine"),
        QStringLiteral("夜の街を歩いていた君の影"),
    };
    // Each in a song of its own and then all of them in one.
    QList<QStringList> songs;
    for (const QString& line : lines) {
        songs.append({line});
    }
    songs.append(lines);

    show(QStringLiteral("flap"));
    m_view->resize(size);
    QTRY_COMPARE(m_view->rootObject()->size(), QSizeF(size));

    for (const QStringList& song : std::as_const(songs)) {
        QList<lw::core::LyricsLine> timed;
        for (const QString& line : song) {
            timed.append({3000 * (timed.size() + 1), line});
        }
        m_publisher->setLyrics(lw::core::LyricsDocument::synced(timed));

        for (qsizetype i = 0; i < song.size(); ++i) {
            goTo(3000 * (i + 1) + 1500);

            const QList<QQuickItem*> boards = itemsNamed(m_view->rootObject(), QStringLiteral("flapTiles"));
            QCOMPARE(boards.size(), 1);
            const QQuickItem* board = boards.first();
            const int columns = board->property("columns").toInt();
            const int rows = board->property("rows").toInt();
            const QStringList cells =
                board->property(board->property("second").toBool() ? "odd" : "even").toStringList();
            QCOMPARE(cells.size(), columns * rows);

            QStringList said;
            for (int row = 0; row < rows; ++row) {
                const QString text = cells.mid(row * columns, columns).join(QString{}).trimmed();
                if (!text.isEmpty()) {
                    said.append(text);
                }
            }
            QString whole = said.join(QLatin1Char(' '));
            whole.replace(QStringLiteral("- "), QString{});
            QString wanted = song.at(i);
            if (this->song()->property("turkish").toBool()) {
                wanted.replace(QLatin1Char('i'), QStringLiteral("İ"));
            }
            wanted = wanted.toUpper();
            if (song.at(i) == lines.at(4)) {
                whole.remove(QLatin1Char(' '));
            }
            QCOMPARE(whole, wanted);

            // And it is all on the screen.
            const QRectF at = board->mapRectToScene(QRectF(0, 0, board->width(), board->height()));
            QVERIFY2(QRectF(QPointF(0, 0), QSizeF(size)).contains(at),
                     qPrintable(QStringLiteral("%1,%2 %3x%4 in a view of %5x%6")
                                    .arg(at.x()).arg(at.y()).arg(at.width()).arg(at.height())
                                    .arg(m_view->width()).arg(m_view->height())));
        }
    }
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::fillsTheScreenWithALineOfAnyLength() {
    // A word of three letters, one line of the usual length and one far longer
    // than a line should be: never fewer than three rows to a screen, and never
    // so many that they cannot be read.
    m_publisher->setLyrics(lw::core::LyricsDocument::synced({
        {3000, QStringLiteral("Yes")},
        {6000, QStringLiteral("First line of the song")},
        {9000,
         QStringLiteral("A line that goes on for a good while longer than any line in a song has "
                        "a right to, and then goes on a little more all the same")},
        {12000, QString{}},
    }));
    holdStill(QStringLiteral("chant"));

    for (const qint64 at : {4500, 7500, 10500}) {
        m_publisher->setPositionMs(at);
        m_view->grabWindow();
        const QList<QQuickItem*> turns = itemsNamed(m_view->rootObject(), QStringLiteral("chantTurn"));
        QCOMPARE(turns.size(), 2);
        for (const QQuickItem* turn : turns) {
            if (turn->property("n").toInt() == song()->property("k").toInt()) {
                const int count = turn->property("count").toInt();
                QVERIFY2(count >= 3 && count <= 8, qPrintable(QString::number(count)));
            }
        }
    }
}

QTEST_MAIN(TestScreenView)

#include "tst_screen_view.moc"
