#include "core/enums.h"
#include "core/fake_clock.h"
#include "core/lyrics_document.h"
#include "core/track_info.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

#include <QColor>
#include <QHash>
#include <QImage>
#include <QList>
#include <QMetaObject>
#include <QObject>
#include <QPair>
#include <QQuickItem>
#include <QQuickView>
#include <QSGRendererInterface>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QSet>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QVector2D>
#include <QVector4D>
#include <QtMath>

#include <algorithm>
#include <array>
#include <cmath>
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

// The same kind of song where it is also known when each word is sung: every one of
// the seven lines in four words, half a second apart.
[[nodiscard]] lw::core::LyricsDocument songOfWords(bool known) {
    const QStringList words{QStringLiteral("Işıkları"), QStringLiteral("open"), QStringLiteral("another"),
                            QStringLiteral("door")};
    QList<lw::core::LyricsLine> lines;
    for (int i = 0; i < 7; ++i) {
        lw::core::LyricsLine line{3000 + 4000 * i, words.join(QLatin1Char(' '))};
        for (int w = 0; known && w < words.size(); ++w) {
            const qint64 at = line.timeMs + 500 * w;
            line.words.append({at, at + 400, words[w]});
        }
        lines.append(line);
    }
    return lw::core::LyricsDocument::synced(lines);
}

// Whether two pictures are the same but for the card's rounding: it now and then puts
// a pixel one step up or down from one drawing to the next, with nothing changed.
[[nodiscard]] bool alike(const QImage& one, const QImage& other) {
    if (one.isNull() || one.size() != other.size()) {
        return false;
    }
    int rounded = 0;
    for (int y = 0; y < one.height(); ++y) {
        for (int x = 0; x < one.width(); ++x) {
            const QRgb a = one.pixel(x, y);
            const QRgb b = other.pixel(x, y);
            if (a == b) {
                continue;
            }
            const int most = std::max({std::abs(qRed(a) - qRed(b)), std::abs(qGreen(a) - qGreen(b)),
                                       std::abs(qBlue(a) - qBlue(b))});
            if (most > 1 || ++rounded > 8) {
                return false;
            }
        }
    }
    return true;
}

// How much of a picture is plainly another in the second, out of a hundred.
[[nodiscard]] double changed(const QImage& one, const QImage& other) {
    if (one.isNull() || one.size() != other.size()) {
        return 100;
    }
    int many = 0;
    for (int y = 0; y < one.height(); ++y) {
        for (int x = 0; x < one.width(); ++x) {
            many += std::abs(qGray(one.pixel(x, y)) - qGray(other.pixel(x, y))) > 24 ? 1 : 0;
        }
    }
    return 100.0 * many / (one.width() * one.height());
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
    void isWhereTheSongIsHoweverItGotThere();
    void keepsTheLineWhereTheSongIsMovedWithinIt();

    void standsStillHoweverLoudItIs_data();
    void standsStillHoweverLoudItIs();
    void breaksOnlyTheWaterWithTheMusic();
    void turnsTheRingsWithoutGrowingThem();

    void drawsInTheColoursChosen_data();
    void drawsInTheColoursChosen();
    void isAsItWasUntilAColourIsChosen_data();
    void isAsItWasUntilAColourIsChosen();
    void drawsWithEachOfItsColours_data();
    void drawsWithEachOfItsColours();
    void drawsInEachOfItsSets_data();
    void drawsInEachOfItsSets();
    void canBeReadInTheColoursOfAnyAlbum();
    void keepsItsWordsOffAChosenGround();
    void isWhiteAtDayAndBlackAtNight();
    void givesWayToAnotherWithoutAComplaint_data();
    void givesWayToAnotherWithoutAComplaint();
    void changesTheColoursOverWithEveryLineOrNot_data();
    void changesTheColoursOverWithEveryLineOrNot();
    void stepsDownWithTheDrumButNeverTooOften();
    void fillsTheScreenWithALineOfAnyLength();
    void waitsForItsWholeSize();
    void drawsTheCoverInEachOfItsLooks_data();
    void drawsTheCoverInEachOfItsLooks();
    void showsAWideCoverWhole_data();
    void showsAWideCoverWhole();
    void turnsTheRecordWithTheSong();
    void findsRoomOnTheBoardForEveryLine_data();
    void findsRoomOnTheBoardForEveryLine();

    void goesByTheWordWhereItIsKnown_data();
    void goesByTheWordWhereItIsKnown();
    void goesByTheLineWhereToldTo_data();
    void goesByTheLineWhereToldTo();
    void hasTheWholeLineOnceItIsSung_data();
    void hasTheWholeLineOnceItIsSung();
    void bringsTheLineInWholeWhereItIsNot_data();
    void bringsTheLineInWholeWhereItIsNot();
    void keepsMovingWhileALineStands_data();
    void keepsMovingWhileALineStands();
    void fallsIntoALetterOfTheLine();
    void showsAllOfALineInAPicture_data();
    void showsAllOfALineInAPicture();
    void holdsNoWordUpUnderTheRoof_data();
    void holdsNoWordUpUnderTheRoof();
    void hidesHowSmallACoverIsBehindTheTime();
    void turnsEachPatternBetweenTheMirrors_data();
    void turnsEachPatternBetweenTheMirrors();
    void slidesItsLinesInFromEitherSide();
    void cutsTheCoverIntoAPattern();
    void swimsInEachOfItsLooks_data();
    void swimsInEachOfItsLooks();
    void blowsForAsLongAsTheSongLasts();
    void blowsOnWhereNobodyKnowsHowLongTheSongIs();
    void drawsTheSmokeInBeforeTheNextSong();
    void blowsOnceForOneSong();
    void takesNoLeapWhereTheSongDoes();
    void bringsEveryLineFromBehindTheStatue_data();
    void bringsEveryLineFromBehindTheStatue();
    void turnsTheStatueWithTheLines_data();
    void turnsTheStatueWithTheLines();

private:
    void show(const QString& look);
    void goTo(qint64 positionMs);
    // The same from far off, since a small step is taken for the player putting itself
    // right and is worn away; and what it looks like there.
    [[nodiscard]] QImage jumpTo(qint64 positionMs);
    // The screen as it is in the middle of the second line, in silence or with
    // everything at its loudest.
    [[nodiscard]] QImage drawn(bool loud);
    void holdStill(const QString& look);
    // On in the song by a little, as it goes there while it plays.
    void goOnTo(double seconds);
    // The colour of the ground in the upper left corner, that far into the song.
    [[nodiscard]] QColor corner(qint64 positionMs);
    [[nodiscard]] QObject* song() const;
    // Whether it is that screen that is drawn, and not the plain one that stands in for
    // it where there is no graphics card.
    [[nodiscard]] bool drawnAs(const QString& look) const;
    [[nodiscard]] bool showsTheWords(const QString& look) const;
    [[nodiscard]] QVariantMap turn(int index) const;
    // What is drawn for the song: the file of its own that each screen is.
    [[nodiscard]] QObject* screenItem() const;
    // The smoke as it has gone after so many seconds of the song from there, in steps of a
    // sixtieth, and how far its front ever got from one to the next.
    [[nodiscard]] double blow(double fromSeconds, double toSeconds);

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

QImage TestScreenView::jumpTo(qint64 positionMs) {
    m_publisher->setPositionMs(positionMs + 60000);
    m_publisher->setPositionMs(positionMs);
    return m_view->grabWindow();
}

QObject* TestScreenView::song() const {
    return m_view->rootObject()->property("song").value<QObject*>();
}

bool TestScreenView::drawnAs(const QString& look) const {
    return m_view->rootObject()->property("drawn").toMap().value(QStringLiteral("id")).toString() == look;
}

// The tiles of the board are blank without a graphics card.
bool TestScreenView::showsTheWords(const QString& look) const {
    return drawnAs(look) && (look != QStringLiteral("flap") ||
                             m_view->rendererInterface()->graphicsApi() != QSGRendererInterface::Software);
}

QObject* TestScreenView::screenItem() const {
    return m_view->rootObject()->findChild<QQuickItem*>(QStringLiteral("screen"))->property("item").value<QObject*>();
}

double TestScreenView::blow(double fromSeconds, double toSeconds) {
    QObject* smoke = screenItem();
    double furthest = 0;
    double last = smoke->property("front").toDouble();
    for (int step = 0; step < qRound((toSeconds - fromSeconds) * 60); ++step) {
        m_publisher->setPositionMs(qRound64((fromSeconds + step / 60.0) * 1000));
        // Not little by little, as where a player puts itself right.
        song()->setProperty("off", 0.0);
        QMetaObject::invokeMethod(song(), "step", Q_ARG(QVariant, QVariant(0.0)));
        QMetaObject::invokeMethod(smoke, "blow", Q_ARG(QVariant, QVariant(1 / 60.0)));
        const double now = smoke->property("front").toDouble();
        furthest = std::max(furthest, std::abs(now - last));
        last = now;
    }
    return furthest;
}

QVariantMap TestScreenView::turn(int index) const {
    return song()->property("turns").toList().value(index).toMap();
}

void TestScreenView::drawsTheWholeSong_data() {
    QTest::addColumn<QString>("look");

    for (const char* look : {"belt", "gatefold", "shadow", "cue", "bars", "arcs", "side", "halves",
                             "flap", "desk", "cover", "ink", "night", "horizon", "stripes",
                             "eclipse", "pool", "reed", "sky", "pull", "label", "blocks", "copy",
                             "spray", "chant", "titles", "inside", "crowd", "kaleidoscope", "fish", "smoke",
                             "statue"}) {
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

// Moved about while it plays, on and back, far and near, stopped and gone on with: a moment
// later the screen is on the line that is sung, and that line has come in.
void TestScreenView::isWhereTheSongIsHoweverItGotThere() {
    lw::core::FakeClock clock(1'000'000);
    m_model->setClock(&clock);
    m_publisher->setLyrics(songOfWords(true));
    holdStill(QStringLiteral("gatefold"));
    m_publisher->setPositionMs(500);
    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);

    const auto play = [&](double seconds) {
        for (int frame = 0; frame < qRound(seconds * 30); ++frame) {
            clock.advanceMs(frame % 3 == 0 ? 34 : 33);
            QMetaObject::invokeMethod(song(), "advance", Q_ARG(QVariant, QVariant(1 / 30.0)));
        }
    };

    // The seven lines begin at three seconds and every four after that.
    quint32 lot = 7;
    const auto draw = [&lot](int below) {
        lot = lot * 1103515245u + 12345u;
        return static_cast<int>((lot >> 16) % static_cast<quint32>(below));
    };
    for (int turn = 0; turn < 400; ++turn) {
        const qint64 before = m_model->positionNowMs();
        qint64 to = before;
        switch (draw(4)) {
        case 0:
            to = draw(29000);
            break;
        case 1:
            to = std::max<qint64>(0, before - draw(4000));
            break;
        case 2:
            to = before + draw(4000);
            break;
        default:
            m_publisher->setPositionMs(before);
            m_publisher->setPlaybackState(lw::core::PlaybackState::Paused);
            play(draw(20) / 10.0);
            m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
            break;
        }
        m_publisher->setPositionMs(to > 29000 ? to - 25000 : to);
        play(0.7 + draw(20) / 10.0);

        const double at = m_model->positionNowMs() / 1000.0;
        const double heard = at + song()->property("lead").toDouble();
        const int line = heard < 3.0 ? 0 : std::min(7, static_cast<int>((heard - 3.0) / 4.0) + 1);
        const double began = line == 0 ? -1e6 : 4.0 * line - 1.0;
        const QString where = QStringLiteral("turn %1: %2 s, from %3 s").arg(turn).arg(at).arg(before / 1000.0);

        QVERIFY2(std::abs(song()->property("t").toDouble() - at) < 0.06, qPrintable(where));
        // The last line steps aside after a while, and a silence comes after it.
        if (heard < 31.0) {
            QVERIFY2(song()->property("k").toInt() == line, qPrintable(where));
            QVERIFY2(song()->property("age").toDouble() > std::min(0.6, heard - began - 0.05), qPrintable(where));
        }
    }
}

// The line stays there where the song is taken back a little way within it: it had come in
// and is still sung.
void TestScreenView::keepsTheLineWhereTheSongIsMovedWithinIt() {
    lw::core::FakeClock clock(1'000'000);
    m_model->setClock(&clock);
    holdStill(QStringLiteral("gatefold"));
    m_publisher->setPositionMs(1000);
    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
    const auto step = [&](double seconds) {
        clock.advanceMs(qRound64(seconds * 1000));
        QMetaObject::invokeMethod(song(), "advance", Q_ARG(QVariant, QVariant(seconds)));
    };

    // Into the middle of the third line, which begins at nine seconds, and back in it.
    step(0.02);
    m_publisher->setPositionMs(10700);
    for (int frame = 0; frame < 20; ++frame) {
        step(0.05);
    }
    QVERIFY(song()->property("age").toDouble() > 0.9);
    m_publisher->setPositionMs(10000);
    QCOMPARE(song()->property("k").toInt(), 3);
    QVERIFY2(song()->property("age").toDouble() > 0.9, qPrintable(song()->property("age").toString()));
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
                             "spray", "titles", "inside", "crowd", "kaleidoscope", "fish", "smoke", "statue"}) {
        QTest::newRow(look) << QString::fromLatin1(look);
    }
}

void TestScreenView::standsStillHoweverLoudItIs() {
    QFETCH(QString, look);

    holdStill(look);
    const QImage quiet = drawn(false);
    QVERIFY(!quiet.isNull());
    QVERIFY(alike(drawn(true), quiet));
}

void TestScreenView::breaksOnlyTheWaterWithTheMusic() {
    holdStill(QStringLiteral("horizon"));
    const QImage quiet = drawn(false);
    const QImage loud = drawn(true);

    // The sun, the sky, the time and the line are all above the horizon.
    const int sea = qFloor(quiet.height() * 0.7);
    const QRect sky(0, 0, quiet.width(), sea);
    const QRect water(0, sea, quiet.width(), quiet.height() - sea);
    QVERIFY(alike(loud.copy(sky), quiet.copy(sky)));
    QVERIFY(!alike(loud.copy(water), quiet.copy(water)));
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

namespace {

// What each screen can be drawn in and what it is before anybody chooses. Nothing
// stands for the album's.
struct Part {
    const char* look;
    const char* name;
    const char* own;
    // What it is read on, where it is read.
    const char* ground;
};

constexpr Part kParts[] = {
    {"belt", "lyrics", "", "band"},
    {"belt", "band", "#fbfbf9", ""},
    {"belt", "stripes", "", ""},
    {"belt", "background", "", ""},
    {"gatefold", "lyrics", "", "background"},
    {"gatefold", "background", "", ""},
    {"gatefold", "page", "", ""},
    {"crowd", "lyrics", "#fff3da", "cards"},
    {"crowd", "cards", "#14606b", ""},
    {"crowd", "wave", "#ff8a4c", ""},
    {"cue", "lyrics", "#171615", "cards"},
    {"cue", "cards", "#fbfcfa", ""},
    {"cue", "background", "#8db3a4", ""},
    {"bars", "lyrics", "#19140c", "background"},
    {"bars", "bars", "#19140c", "background"},
    {"bars", "background", "#e6a71e", ""},
    {"eclipse", "light", "#ff9945", ""},
    {"eclipse", "whiteLight", "#000000", ""},
    {"reed", "lyrics", "#171726", "background"},
    {"reed", "light", "#ff7854", ""},
    {"reed", "background", "#edf0f2", ""},
    {"sky", "lyrics", "#fbfcff", "background"},
    {"sky", "background", "#2666cc", ""},
    {"pull", "lyrics", "#ffb4a2", "background"},
    {"pull", "threads", "#8f3148", ""},
    {"pull", "background", "#4a0d2a", ""},
    {"label", "lyrics", "#eefaf4", "tape"},
    {"label", "tape", "#0c6b47", ""},
    {"label", "background", "#f4d3da", ""},
    {"blocks", "lyrics", "#ffffff", "background"},
    {"blocks", "background", "#e2000f", ""},
    {"copy", "lyrics", "#e2000f", "background"},
    {"copy", "background", "#ffffff", ""},
    {"spray", "lyrics", "#d6000c", "background"},
    {"spray", "background", "#f6f6f6", ""},
    {"chant", "lyrics", "#ffffff", "background"},
    {"chant", "background", "#e2000f", ""},
    {"side", "lyrics", "#ffffff", "background"},
    {"side", "clock", "", "background"},
    {"side", "background", "#000000", ""},
    {"halves", "lyrics", "#f6f6f4", "background"},
    {"halves", "background", "#0a0a0a", ""},
    {"flap", "background", "#ee6a26", ""},
    {"ink", "lyrics", "#121212", "background"},
    {"ink", "clock", "#121212", "background"},
    {"ink", "background", "#ffffff", ""},
    {"night", "lamps", "#ff3a22", ""},
};

[[nodiscard]] double brightness(const QColor& colour) {
    const auto of = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * of(colour.redF()) + 0.7152 * of(colour.greenF()) + 0.0722 * of(colour.blueF());
}

[[nodiscard]] double apart(const QColor& one, const QColor& other) {
    const double a = brightness(one);
    const double b = brightness(other);
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

// The screens that come in sets of colours, the one each comes with first.
struct Sets {
    const char* screen;
    const char* look;
    std::array<const char*, 5> names;
};

constexpr Sets kSets[] = {
    {"statue", "sway", {"ink", "night", "vase", "aegean", "bronze"}},
    {"kaleidoscope", "petals", {"garden", "plum", "autumn", "lagoon", "silver"}},
    {"kaleidoscope", "glass", {"garden", "plum", "autumn", "lagoon", "silver"}},
    {"kaleidoscope", "marbling", {"garden", "plum", "autumn", "lagoon", "silver"}},
    {"fish", "leaves", {"ember", "dusk", "koi", "gold", "reef"}},
    {"smoke", "", {"ember", "night", "milk", "honey", "rose"}},
};

// Words are read on what is behind them, and where the statue or the smoke is it is that.
[[nodiscard]] QString unread(const QString& screen, const QVariantMap& made) {
    const auto of = [&](const char* part) { return made.value(QLatin1String(part)).value<QColor>(); };
    if (screen != QStringLiteral("statue") && screen != QStringLiteral("smoke")) {
        return {};
    }
    const QColor ground = of("background");
    const QColor thing = of(qPrintable(screen));
    // Light words throw a shadow on the smoke, and need less.
    const double least = screen == QStringLiteral("smoke") ? 2.35 : 2.95;
    if (apart(of("lyrics"), ground) > 2.95 && apart(of("over"), thing) > least) {
        return {};
    }
    return QStringLiteral("%1: %2 on %3 and %4 on %5")
        .arg(screen, of("lyrics").name(), ground.name(), of("over").name(), thing.name());
}

const QVariantMap kDay{{QStringLiteral("h"), 14}, {QStringLiteral("m"), 5}, {QStringLiteral("s"), 0}};
const QVariantMap kNight{{QStringLiteral("h"), 22}, {QStringLiteral("m"), 5}, {QStringLiteral("s"), 0}};

}  // namespace

void TestScreenView::isAsItWasUntilAColourIsChosen_data() {
    QTest::addColumn<QString>("look");
    QTest::addColumn<QString>("part");
    QTest::addColumn<QString>("own");
    for (const Part& part : kParts) {
        QTest::addRow("%s %s", part.look, part.name)
            << QString::fromLatin1(part.look) << QString::fromLatin1(part.name) << QString::fromLatin1(part.own);
    }
}

void TestScreenView::isAsItWasUntilAColourIsChosen() {
    QFETCH(QString, look);
    QFETCH(QString, part);
    QFETCH(QString, own);

    show(look);
    if (!drawnAs(look)) {
        QSKIP("No graphics card to draw it with.");
    }
    m_view->rootObject()->setProperty("pinnedTime", kDay);
    QVERIFY(QMetaObject::invokeMethod(song(), "tick"));

    const QVariantMap tones = song()->property("tones").toMap();
    const QColor is = song()->property("options").toMap().value(part).value<QColor>();
    QVERIFY(is.isValid());
    if (own.isEmpty()) {
        // One of the cover's, and the same one when it is asked for by name.
        const QVariantList all = tones.values();
        QVERIFY(std::any_of(all.cbegin(), all.cend(),
                            [&](const QVariant& tone) { return tone.value<QColor>() == is; }));
        m_view->rootObject()->setProperty(
            "options", QVariantMap{{look, QVariantMap{{part, QStringLiteral("album")}}}});
        QCOMPARE(song()->property("options").toMap().value(part).value<QColor>(), is);
    } else {
        QCOMPARE(is.name(), own);
    }
}

void TestScreenView::drawsWithEachOfItsColours_data() {
    isAsItWasUntilAColourIsChosen_data();
}

// Whatever is offered has to be seen on the screen, and without the screen being
// opened again.
void TestScreenView::drawsWithEachOfItsColours() {
    QFETCH(QString, look);
    QFETCH(QString, part);

    holdStill(look);
    if (!drawnAs(look)) {
        QSKIP("No graphics card to draw it with.");
    }
    m_view->rootObject()->setProperty("pinnedTime", kDay);
    QVERIFY(QMetaObject::invokeMethod(song(), "tick"));

    // None of them has this one, light or dark, before it is chosen. In the crowd it
    // comes up by itself where somebody's face meets a card.
    const QColor teal(QStringLiteral("#12dcc0"));
    const auto share = [&] {
        const QImage drawn = m_view->grabWindow();
        int found = 0;
        int all = 0;
        for (int y = 0; y < drawn.height(); y += 2) {
            for (int x = 0; x < drawn.width(); x += 2) {
                const QColor at = drawn.pixelColor(x, y);
                const bool same = std::abs(at.hsvHue() - teal.hsvHue()) <= 9 && at.hsvSaturation() > 40;
                found += same && at.value() > 25 ? 1 : 0;
                ++all;
            }
        }
        return 100.0 * found / all;
    };

    // Ink's clock is there for all to see while nobody sings.
    goTo(part == QStringLiteral("clock") ? 14500 : 7500);
    const double before = share();
    QVariantMap chosen{{part, teal.name()}};
    if (part == QStringLiteral("whiteLight")) {
        chosen.insert(QStringLiteral("white"), true);
    }
    m_view->rootObject()->setProperty("options", QVariantMap{{look, chosen}});
    static_cast<void>(share());
    const double after = share();
    const double most = look == QStringLiteral("crowd") ? 1.3 : 0.1;
    QVERIFY2(before < most && after > before + 0.5, qPrintable(QStringLiteral("%1 and then %2").arg(before).arg(after)));
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::drawsInEachOfItsSets_data() {
    QTest::addColumn<QString>("screen");
    QTest::addColumn<QString>("look");
    QTest::addColumn<QStringList>("names");
    for (const Sets& sets : kSets) {
        QStringList names;
        for (const char* name : sets.names) {
            names.append(QString::fromLatin1(name));
        }
        QTest::addRow("%s %s", sets.screen, sets.look)
            << QString::fromLatin1(sets.screen) << QString::fromLatin1(sets.look) << names;
    }
}

// No two sets of a screen look alike, and its words can be read in all of them.
void TestScreenView::drawsInEachOfItsSets() {
    QFETCH(QString, screen);
    QFETCH(QString, look);
    QFETCH(QStringList, names);

    holdStill(screen);
    if (!drawnAs(screen)) {
        QSKIP("No graphics card to draw it with.");
    }
    const auto choose = [&](QVariantMap chosen) {
        if (!look.isEmpty()) {
            chosen.insert(QStringLiteral("look"), look);
        }
        m_view->rootObject()->setProperty("options", QVariantMap{{screen, chosen}});
        return song()->property("options").toMap();
    };
    const QString colours = QStringLiteral("colours");
    const QVariantMap own = choose({});

    // How much of each colour there is on the whole display.
    QList<std::array<double, 3>> seen;
    for (const QString& name : names) {
        const QVariantMap made = choose({{colours, name}});
        QCOMPARE(made == own, name == names.first());
        QVERIFY2(unread(screen, made).isEmpty(), qPrintable(name + QLatin1Char(' ') + unread(screen, made)));

        const QImage drawn = jumpTo(5000);
        std::array<double, 3> is{};
        int all = 0;
        for (int y = 0; y < drawn.height(); y += 4) {
            for (int x = 0; x < drawn.width(); x += 4) {
                const QRgb at = drawn.pixel(x, y);
                is[0] += qRed(at);
                is[1] += qGreen(at);
                is[2] += qBlue(at);
                ++all;
            }
        }
        for (double& one : is) {
            one /= all;
        }
        for (int i = 0; i < seen.size(); ++i) {
            const double off = std::abs(is[0] - seen[i][0]) + std::abs(is[1] - seen[i][1]) + std::abs(is[2] - seen[i][2]);
            QVERIFY2(off > 6, qPrintable(QStringLiteral("%1 like %2: %3").arg(name, names[i]).arg(off)));
        }
        seen.append(is);
    }

    // One there is no more, and a colour kept from when they were chosen one by one.
    QCOMPARE(choose({{colours, QStringLiteral("nosuchset")}}), own);
    QCOMPARE(choose({{QStringLiteral("lyrics"), QStringLiteral("#12dcc0")}}), own);
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::canBeReadInTheColoursOfAnyAlbum() {
    show(QStringLiteral("side"));
    m_view->rootObject()->setProperty("pinnedTime", kDay);
    m_view->rootObject()->setProperty("sampleArt", QUrl(QStringLiteral("qrc:/no-such-cover.jpg")));

    const QList<QStringList> covers{{QStringLiteral("#f4c400"), QStringLiteral("#fff2b0"), QStringLiteral("#2a2a10")},
                                    {QStringLiteral("#ffffff")},
                                    {QStringLiteral("#000000")},
                                    {QStringLiteral("#7a7a7a"), QStringLiteral("#d8d8d8")},
                                    {QStringLiteral("#0000ff"), QStringLiteral("#00ffff")},
                                    {QStringLiteral("#ff0000"), QStringLiteral("#00ff00")}};
    for (const QStringList& cover : covers) {
        m_view->rootObject()->setProperty("samplePalette", QVariant(cover));
        for (const Part& part : kParts) {
            if (*part.ground == '\0') {
                continue;
            }
            const QString look = QString::fromLatin1(part.look);
            QVariantMap all;
            for (const Part& other : kParts) {
                if (look == QLatin1String(other.look)) {
                    all.insert(QString::fromLatin1(other.name), QStringLiteral("album"));
                }
            }
            m_view->rootObject()->setProperty("options", QVariantMap{{look, all}});
            m_view->rootObject()->setProperty("look", look);
            if (!drawnAs(look)) {
                continue;
            }
            const QVariantMap made = song()->property("options").toMap();
            const QColor words = made.value(QString::fromLatin1(part.name)).value<QColor>();
            const QColor ground = made.value(QString::fromLatin1(part.ground)).value<QColor>();
            QVERIFY2(apart(words, ground) > 2.95,
                     qPrintable(QStringLiteral("%1 %2: %3 on %4").arg(look, QLatin1String(part.name), words.name(), ground.name())));
        }
        for (const Sets& sets : kSets) {
            const QString screen = QString::fromLatin1(sets.screen);
            m_view->rootObject()->setProperty(
                "options", QVariantMap{{screen, QVariantMap{{QStringLiteral("colours"), QStringLiteral("album")}}}});
            m_view->rootObject()->setProperty("look", screen);
            if (drawnAs(screen)) {
                const QString said = unread(screen, song()->property("options").toMap());
                QVERIFY2(said.isEmpty(), qPrintable(said));
            }
        }
    }
}

// Only the ground is chosen, and the words nobody chose a colour for are still read.
void TestScreenView::keepsItsWordsOffAChosenGround() {
    show(QStringLiteral("side"));
    m_view->rootObject()->setProperty("pinnedTime", kDay);

    for (const char* ground : {"#ffffff", "#000000", "#ffd21f", "#1747e0", "#e2000f", "#808080", "#12dcc0"}) {
        for (const Part& part : kParts) {
            if (*part.ground == '\0') {
                continue;
            }
            const QString look = QString::fromLatin1(part.look);
            m_view->rootObject()->setProperty(
                "options", QVariantMap{{look, QVariantMap{{QString::fromLatin1(part.ground), QString::fromLatin1(ground)}}}});
            m_view->rootObject()->setProperty("look", look);
            if (!drawnAs(look)) {
                continue;
            }
            const QVariantMap made = song()->property("options").toMap();
            const QColor words = made.value(QString::fromLatin1(part.name)).value<QColor>();
            QCOMPARE(made.value(QString::fromLatin1(part.ground)).value<QColor>(), QColor(QLatin1String(ground)));
            QVERIFY2(apart(words, QColor(QLatin1String(ground))) > 2.95,
                     qPrintable(QStringLiteral("%1 %2: %3 on %4").arg(look, QLatin1String(part.name), words.name(), QLatin1String(ground))));
        }
    }

    // One the user did choose is theirs, read or not.
    m_view->rootObject()->setProperty("look", QStringLiteral("side"));
    m_view->rootObject()->setProperty(
        "options", QVariantMap{{QStringLiteral("side"), QVariantMap{{QStringLiteral("lyrics"), QStringLiteral("#fefefe")},
                                                                    {QStringLiteral("background"), QStringLiteral("#ffffff")}}}});
    QCOMPARE(song()->property("options").toMap().value(QStringLiteral("lyrics")).toString(), QStringLiteral("#fefefe"));
}

void TestScreenView::isWhiteAtDayAndBlackAtNight() {
    holdStill(QStringLiteral("ink"));
    const auto page = [&](const QVariantMap& time) {
        m_view->rootObject()->setProperty("pinnedTime", time);
        QMetaObject::invokeMethod(song(), "tick");
        return corner(7500);
    };
    // Without a graphics card white comes out a step short of it.
    QVERIFY(page(kDay).lightness() >= 254);
    QCOMPARE(page(kNight), QColor(Qt::black));

    // A page of the user's own is that by night too.
    const QString blue = QStringLiteral("#1747e0");
    m_view->rootObject()->setProperty(
        "options", QVariantMap{{QStringLiteral("ink"), QVariantMap{{QStringLiteral("background"), blue}}}});
    for (const QVariantMap& time : {kNight, kDay}) {
        const QColor is = page(time);
        QVERIFY(std::abs(is.red() - 0x17) <= 1 && std::abs(is.green() - 0x47) <= 1 && std::abs(is.blue() - 0xe0) <= 1);
    }
}

void TestScreenView::givesWayToAnotherWithoutAComplaint_data() {
    drawsTheWholeSong_data();
}

// The one before is still there for a moment as the next takes over, and must not
// be left asking for a colour that nobody gives it.
void TestScreenView::givesWayToAnotherWithoutAComplaint() {
    QFETCH(QString, look);

    show(look);
    for (const char* next : {"shadow", "blocks", "night"}) {
        goTo(7500);
        m_view->rootObject()->setProperty("look", QString::fromLatin1(next));
        goTo(7500);
        m_view->rootObject()->setProperty("look", look);
    }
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

void TestScreenView::drawsTheCoverInEachOfItsLooks_data() {
    QTest::addColumn<QString>("screen");
    QTest::addColumn<QString>("look");
    for (const char* screen : {"belt", "gatefold"}) {
        for (const char* look : {"cover", "record", "dots", "colours"}) {
            QTest::addRow("%s %s", screen, look) << QString::fromLatin1(screen) << QString::fromLatin1(look);
        }
    }
}

// With a square cover, a wide one after it, the same one again and none: each is on the
// screen once it has come, and nothing of it answers the sound.
void TestScreenView::drawsTheCoverInEachOfItsLooks() {
    QFETCH(QString, screen);
    QFETCH(QString, look);

    QTemporaryDir folder;
    const auto cover = [&](const char* name, int width, const QColor& colour) {
        QImage flat(width, 300, QImage::Format_RGB32);
        flat.fill(colour);
        const QString path = folder.filePath(QString::fromLatin1(name));
        return flat.save(path) ? QUrl::fromLocalFile(path) : QUrl();
    };
    const QUrl square = cover("square.png", 300, QColor(18, 220, 192));
    const QUrl wide = cover("wide.png", 534, QColor(226, 0, 15));

    holdStill(screen);
    m_view->rootObject()->setProperty(
        "options", QVariantMap{{screen, QVariantMap{{QStringLiteral("look"), look}}}});
    const bool plain = m_view->rootObject()->property("plain").toBool();
    // Without a graphics card there is only the one that is a picture on a page.
    QCOMPARE(song()->property("options").toMap().value(QStringLiteral("look")).toString(),
             plain ? QStringLiteral("cover") : look);

    // How much of the screen is about that hue, in hundredths.
    const auto share = [this](const QColor& of) {
        const QImage drawn = m_view->grabWindow();
        int found = 0;
        for (int y = 0; y < drawn.height(); y += 3) {
            for (int x = 0; x < drawn.width(); x += 3) {
                const QColor at = drawn.pixelColor(x, y);
                const int off = std::abs(at.hsvHue() - of.hsvHue());
                found += at.hsvSaturation() > 120 && std::min(off, 360 - off) <= 12 ? 1 : 0;
            }
        }
        return 900.0 * found / (drawn.width() * drawn.height());
    };
    const auto shows = [&](const QUrl& art, const QStringList& palette) {
        m_view->rootObject()->setProperty("samplePalette", QVariant(palette));
        m_view->rootObject()->setProperty("sampleArt", art);
    };

    // The colours the screen makes from a cover are left grey, to tell them from it. In
    // the dots it is drawn in those and in nothing else.
    const bool inked = !plain && look == QStringLiteral("dots");
    const QStringList greys{QStringLiteral("#909090"), QStringLiteral("#303030")};
    const QColor teal(18, 220, 192);
    const QColor red(226, 0, 15);
    shows(square, inked ? QStringList{teal.name()} : greys);
    QTRY_VERIFY2(share(teal) > 1.0, qPrintable(QString::number(share(teal))));
    shows(wide, inked ? QStringList{red.name()} : greys);
    QTRY_VERIFY(share(red) > 1.0 && share(teal) < 0.1);
    shows(square, inked ? QStringList{teal.name()} : greys);
    QTRY_VERIFY(share(teal) > 1.0 && share(red) < 0.1);

    const QImage quiet = drawn(false);
    QVERIFY(alike(drawn(true), quiet));

    // Another again before the last has come, and then none.
    shows(wide, greys);
    shows(square, greys);
    shows(QUrl{}, greys);
    QTRY_VERIFY(share(teal) < 0.1 && share(red) < 0.1);
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));

    // It may still have one of them open, and the folder goes first.
    m_view.reset();
}

void TestScreenView::showsAWideCoverWhole_data() {
    QTest::addColumn<QString>("screen");
    QTest::newRow("belt") << QStringLiteral("belt");
    QTest::newRow("gatefold") << QStringLiteral("gatefold");
}

// The picture of a video is not cut to a square: its left and its right are both there,
// and it is as wide for its height as it was.
void TestScreenView::showsAWideCoverWhole() {
    QFETCH(QString, screen);

    QTemporaryDir folder;
    QImage picture(534, 300, QImage::Format_RGB32);
    picture.fill(QColor(18, 220, 192));
    for (int y = 0; y < picture.height(); ++y) {
        for (int x = 0; x < 40; ++x) {
            picture.setPixelColor(x, y, QColor(226, 0, 15));
            picture.setPixelColor(picture.width() - 1 - x, y, QColor(23, 71, 224));
        }
    }
    const QString path = folder.filePath(QStringLiteral("wide.png"));
    QVERIFY(picture.save(path));

    holdStill(screen);
    m_view->rootObject()->setProperty("samplePalette", QStringList{QStringLiteral("#909090")});
    m_view->rootObject()->setProperty("sampleArt", QUrl::fromLocalFile(path));

    const auto bounds = [this] {
        const QImage drawn = m_view->grabWindow();
        QRect all;
        bool left = false;
        bool right = false;
        for (int y = 0; y < drawn.height(); ++y) {
            for (int x = 0; x < drawn.width(); ++x) {
                const QColor at = drawn.pixelColor(x, y);
                if (at.hsvSaturation() < 190 || at.value() < 170) {
                    continue;
                }
                all |= QRect(x, y, 1, 1);
                left = left || (at.red() > 200 && at.green() < 40);
                right = right || (at.blue() > 200 && at.green() < 100);
            }
        }
        return left && right ? all : QRect();
    };
    QTRY_VERIFY(!bounds().isEmpty());
    const QRect is = bounds();
    const double shape = double(is.width()) / is.height();
    QVERIFY2(std::abs(shape - 1.78) < 0.04, qPrintable(QString::number(shape)));
    m_view.reset();
}

void TestScreenView::turnsTheRecordWithTheSong() {
    holdStill(QStringLiteral("gatefold"));
    if (m_view->rootObject()->property("plain").toBool()) {
        QSKIP("No graphics card to draw it with.");
    }
    QTemporaryDir folder;
    QImage halves(300, 300, QImage::Format_RGB32);
    halves.fill(Qt::white);
    for (int y = 0; y < 150; ++y) {
        for (int x = 0; x < 300; ++x) {
            halves.setPixelColor(x, y, Qt::black);
        }
    }
    const QString path = folder.filePath(QStringLiteral("halves.png"));
    QVERIFY(halves.save(path));
    m_view->rootObject()->setProperty(
        "options", QVariantMap{{QStringLiteral("gatefold"), QVariantMap{{QStringLiteral("look"), QStringLiteral("record")}}}});
    m_view->rootObject()->setProperty("samplePalette", QStringList{QStringLiteral("#909090")});
    m_view->rootObject()->setProperty("sampleArt", QUrl::fromLocalFile(path));

    // A little above the middle of the label, and as far below it.
    const auto light = [this](qint64 at, int y) {
        m_publisher->setPositionMs(at);
        return m_view->grabWindow().pixelColor(270, 270 + y).lightness();
    };
    // Once it has come all the way.
    QTRY_VERIFY(light(9000, 40) > 240 && light(9000, -40) < 15);
    QVERIFY(light(13500, 40) < 15);
    QVERIFY(light(13500, -40) > 240);
    m_view.reset();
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

// The ones that can show when each word is sung.
void TestScreenView::goesByTheWordWhereItIsKnown_data() {
    drawsTheWholeSong_data();
}

void TestScreenView::goesByTheWordWhereItIsKnown() {
    QFETCH(QString, look);

    m_publisher->setLyrics(songOfWords(true));
    holdStill(look);
    if (!showsTheWords(look)) {
        QSKIP("No graphics card to draw it with.");
    }

    // There is more to see once the last word is there. In some of them each line is set
    // another way.
    const bool alwaysTheSame = !QStringList{QStringLiteral("titles"), QStringLiteral("inside"), QStringLiteral("crowd")}.contains(look);
    for (int line = alwaysTheSame ? 6 : 0; line < 7; ++line) {
        const qint64 from = 3000 + 4000 * line;
        for (const int at : {-300, 0, 60, 550, 1100, 1700}) {
            QVERIFY(!jumpTo(from + at).isNull());
        }
        const QImage early = jumpTo(from + 1000);
        QVERIFY2(!alike(jumpTo(from + 2100), early), qPrintable(QString::number(line)));
    }
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::goesByTheLineWhereToldTo_data() {
    drawsTheWholeSong_data();
}

// As it is with a song nothing is known of but its lines, and back again.
void TestScreenView::goesByTheLineWhereToldTo() {
    QFETCH(QString, look);

    m_publisher->setLyrics(songOfWords(false));
    holdStill(look);
    if (!showsTheWords(look)) {
        QSKIP("No graphics card to draw it with.");
    }
    const auto twoWordsIn = [this]() { return jumpTo(7700); };
    const QImage byLine = twoWordsIn();
    m_publisher->setLyrics(songOfWords(true));
    const QImage byWord = twoWordsIn();
    QVERIFY(changed(byWord, byLine) > 0.2);

    m_view->rootObject()->setProperty(
        "options", QVariantMap{{look, QVariantMap{{QStringLiteral("words"), false}}}});
    QCOMPARE(changed(twoWordsIn(), byLine), 0.0);
    m_view->rootObject()->setProperty("options", QVariantMap{});
    QCOMPARE(changed(twoWordsIn(), byWord), 0.0);
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::hasTheWholeLineOnceItIsSung_data() {
    drawsTheWholeSong_data();
}

void TestScreenView::hasTheWholeLineOnceItIsSung() {
    QFETCH(QString, look);

    m_publisher->setLyrics(songOfWords(false));
    holdStill(look);
    if (!showsTheWords(look)) {
        QSKIP("No graphics card to draw it with.");
    }
    if (look == QStringLiteral("titles")) {
        QSKIP("It sets a line another way where its words are not timed.");
    }
    const QImage byLine = jumpTo(7000 + 2600);
    m_publisher->setLyrics(songOfWords(true));
    const double threeWordsIn = changed(jumpTo(7000 + 1300), byLine);
    const double after = changed(jumpTo(7000 + 2600), byLine);
    // A word by itself may be a pixel from where it is in the line, but none is missing.
    QVERIFY2(after < threeWordsIn * 0.8,
             qPrintable(QStringLiteral("%1 and then %2").arg(threeWordsIn).arg(after)));
}

void TestScreenView::bringsTheLineInWholeWhereItIsNot_data() {
    QTest::addColumn<bool>("known");
    QTest::newRow("words") << true;
    QTest::newRow("lines") << false;
}

void TestScreenView::bringsTheLineInWholeWhereItIsNot() {
    QFETCH(bool, known);

    m_publisher->setLyrics(songOfWords(known));
    holdStill(QStringLiteral("titles"));
    goTo(4000);

    const QList<QQuickItem*> turns = itemsNamed(m_view->rootObject(), QStringLiteral("titlesTurn"));
    QCOMPARE(turns.size(), 2);
    for (QQuickItem* turn : turns) {
        if (turn->property("n").toInt() != song()->property("k").toInt()) {
            continue;
        }
        QCOMPARE(turn->property("timed").toBool(), known);
        const QVariantList words = turn->property("words").toMap().value(QStringLiteral("list")).toList();
        QCOMPARE(words.size(), 4);
        const double last = words.last().toMap().value(QStringLiteral("s")).toDouble();
        if (known) {
            QCOMPARE(last, 1.5);
        } else {
            // Nothing made up about when it is sung: only just behind the first.
            QVERIFY2(last < 0.25, qPrintable(QString::number(last)));
        }
    }
}

void TestScreenView::keepsMovingWhileALineStands_data() {
    QTest::addColumn<QString>("look");
    for (const char* look : {"titles", "inside", "crowd"}) {
        QTest::newRow(look) << QString::fromLatin1(look);
    }
}

// Nothing new comes between one line and the next where only the lines are timed, and
// a screen this large must not look as if it had stopped.
void TestScreenView::keepsMovingWhileALineStands() {
    QFETCH(QString, look);

    m_publisher->setLyrics(songOfWords(false));
    holdStill(look);
    if (!drawnAs(look)) {
        QSKIP("No graphics card to draw it with.");
    }
    for (int line = 0; line < 7; ++line) {
        const qint64 from = 3000 + 4000 * line;
        const QImage early = jumpTo(from + 1500);
        QVERIFY2(!alike(jumpTo(from + 2500), early), qPrintable(QString::number(line)));
    }
}

void TestScreenView::fallsIntoALetterOfTheLine() {
    m_publisher->setLyrics(songOfWords(false));
    holdStill(QStringLiteral("inside"));
    auto* inside = m_view->rootObject()
                       ->findChild<QQuickItem*>(QStringLiteral("screen"))
                       ->property("item")
                       .value<QObject*>();

    // The song's name, seven lines and its name again.
    QCOMPARE(inside->property("sheets").toList().size(), 9);

    (void)jumpTo(5000);
    QCOMPARE(inside->property("c").toInt(), 1);
    QCOMPARE(inside->property("fallen").toDouble(), 0.0);
    (void)jumpTo(6750);
    QCOMPARE(inside->property("c").toInt(), 1);
    const double fallen = inside->property("fallen").toDouble();
    QVERIFY2(fallen > 0.2 && fallen < 0.8, qPrintable(QString::number(fallen)));
    // It is there as the line begins.
    (void)jumpTo(7100);
    QCOMPARE(inside->property("c").toInt(), 2);
    QCOMPARE(inside->property("fallen").toDouble(), 0.0);

    // Of two words no letter shuts anything in, so there is a way out below them.
    m_publisher->setLyrics(lw::core::LyricsDocument::synced(
        {{3000, QStringLiteral("Uzun yıllı")}, {6000, QStringLiteral("Last line")}}));
    (void)jumpTo(4500);
    for (const QQuickItem* sheet : itemsNamed(m_view->rootObject(), QStringLiteral("insideSheet"))) {
        if (sheet->property("n").toInt() == 1) {
            QCOMPARE(sheet->property("gate").toMap().value(QStringLiteral("word")).toInt(), -1);
        }
    }
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::showsAllOfALineInAPicture_data() {
    QTest::addColumn<bool>("known");
    QTest::addColumn<QSize>("shape");
    for (const bool known : {true, false}) {
        const QByteArray by = known ? "words" : "lines";
        QTest::newRow((by + ", square").constData()) << known << QSize(720, 720);
        QTest::newRow((by + ", upright").constData()) << known << QSize(540, 960);
        QTest::newRow((by + ", wide").constData()) << known << QSize(960, 540);
    }
}

// Some settings of a line have it go by, or come a word at a time. A picture is one
// moment of the song and would have a part of the line in it.
void TestScreenView::showsAllOfALineInAPicture() {
    QFETCH(bool, known);
    QFETCH(QSize, shape);

    m_publisher->setLyrics(songOfWords(known));
    holdStill(QStringLiteral("titles"));
    m_view->rootObject()->setProperty("posed", true);
    m_view->rootObject()->setSize(shape);

    QSet<QString> kinds;
    for (int line = 0; line < 7; ++line) {
        QVERIFY(!jumpTo(3000 + 4000 * line + 2600).isNull());
        for (QQuickItem* turn : itemsNamed(m_view->rootObject(), QStringLiteral("titlesTurn"))) {
            if (turn->property("n").toInt() != song()->property("k").toInt()) {
                continue;
            }
            const QVariantMap plan = turn->property("plan").toMap();
            const QString kind = plan.value(QStringLiteral("kind")).toString();
            kinds.insert(kind);
            QVERIFY2(kind != QLatin1String("pan") && kind != QLatin1String("full"), qPrintable(kind));
            QVERIFY(!plan.value(QStringLiteral("timed")).toBool());

            // Said over and over it is there whole once, in the middle. In the others
            // every word is, but for the ones cut to their own block or turned in it.
            if (kind != QLatin1String("glide") && kind != QLatin1String("slide") &&
                kind != QLatin1String("rows") && kind != QLatin1String("stairs")) {
                continue;
            }
            int seen = 0;
            QList<QQuickItem*> left{turn};
            while (!left.isEmpty()) {
                QQuickItem* one = left.takeLast();
                left.append(one->childItems());
                if (!one->inherits("QQuickText") || !one->isVisible() || one->width() <= 0) {
                    continue;
                }
                const QRectF at = one->mapRectToItem(m_view->rootObject(), one->boundingRect());
                QVERIFY2(at.left() > -1 && at.right() < shape.width() + 1,
                         qPrintable(QStringLiteral("%1: \"%2\" from %3 to %4")
                                        .arg(kind, one->property("text").toString())
                                        .arg(at.left())
                                        .arg(at.right())));
                ++seen;
            }
            QVERIFY2(seen > 0, qPrintable(kind));
        }
    }
    QVERIFY(kinds.size() >= 5);
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::holdsNoWordUpUnderTheRoof_data() {
    QTest::addColumn<QSize>("shape");
    QTest::newRow("wide") << QSize(960, 540);
    QTest::newRow("wider") << QSize(1260, 540);
    QTest::newRow("square") << QSize(720, 720);
    QTest::newRow("upright") << QSize(540, 960);
}

// The roof is as much of the height whatever the shape, and the words began a number of
// rows down: on an upright display half of the first row was behind the lamps.
void TestScreenView::holdsNoWordUpUnderTheRoof() {
    QFETCH(QSize, shape);

    m_publisher->setLyrics(lw::core::LyricsDocument::synced({
        {3000, QStringLiteral("Placeholder words that go on for long enough to fill it all")},
        {12000, QString{}},
    }));
    holdStill(QStringLiteral("crowd"));
    if (!drawnAs(QStringLiteral("crowd"))) {
        QSKIP("No graphics card to draw it with.");
    }
    m_view->rootObject()->setSize(shape);
    QVERIFY(!jumpTo(6000).isNull());

    const QList<QQuickItem*> sheets = itemsNamed(m_view->rootObject(), QStringLiteral("crowdSheet"));
    QCOMPARE(sheets.size(), 2);
    for (const QQuickItem* sheet : sheets) {
        const QQuickItem* stand = sheet->parentItem();
        // As the shader has it: how far down the roof goes, and how much of either end
        // of the lowest row is out of sight.
        QVERIFY(sheet->y() > stand->height() * 0.072);
        QVERIFY(sheet->y() + sheet->height() < stand->height() * 0.96);
        QVERIFY(sheet->x() > stand->width() * 0.04);
        QVERIFY(sheet->x() + sheet->width() < stand->width() * 0.96);
        QVERIFY(sheet->height() > stand->height() * 0.8);
    }
}

// Digits as large as the screen would show every pixel of a small cover, and what it
// says in half its letters.
void TestScreenView::hidesHowSmallACoverIsBehindTheTime() {
    QTemporaryDir folder;
    const auto cover = [&](const char* name, const auto& colourAt) {
        QImage picture(150, 150, QImage::Format_RGB32);
        for (int y = 0; y < picture.height(); ++y) {
            for (int x = 0; x < picture.width(); ++x) {
                picture.setPixelColor(x, y, colourAt(x, y));
            }
        }
        const QString path = folder.filePath(QString::fromLatin1(name));
        return picture.save(path) ? path : QString{};
    };

    holdStill(QStringLiteral("cover"));
    if (!drawnAs(QStringLiteral("cover"))) {
        QSKIP("No graphics card to draw it with.");
    }

    // Until the picture is there the digits are in one colour, which proves nothing.
    const auto wear = [&](const QString& path) {
        const QList<QQuickItem*> screens = itemsNamed(m_view->rootObject(), QStringLiteral("coverScreen"));
        QVERIFY(screens.size() == 1 && !path.isEmpty());
        m_publisher->setArtworkPath(path);
        QTRY_VERIFY(screens.first()->property("covered").toBool());
        for (int frame = 0; frame < 5; ++frame) {
            QVERIFY(!m_view->grabWindow().isNull());
            QTest::qWait(20);
        }
    };

    // How light it is in the stem of the first digit, a one: the least and the most.
    const auto inTheOne = [&] {
        const QImage picture = m_view->grabWindow();
        const qreal ratio = picture.width() / 960.0;
        QPair<int, int> found(255, 0);
        for (int y = 100; y < 210; ++y) {
            for (int x = 148; x < 172; ++x) {
                const int light = qGray(picture.pixel(int(x * ratio), int(y * ratio)));
                found = {qMin(found.first, light), qMax(found.second, light)};
            }
        }
        return found;
    };
    // Black and white by turns, as the finest drawing on so small a cover is.
    const QString fine = cover("fine.png", [](int x, int y) { return (x / 2 + y / 2) % 2 ? Qt::white : Qt::black; });
    wear(fine);
    QPair<int, int> light = inTheOne();
    QVERIFY2(light.first > 40 && light.second - light.first < 40,
             qPrintable(QStringLiteral("%1 to %2").arg(light.first).arg(light.second)));

    // And a white cover is not taken for the page.
    const QString white = cover("white.png", [](int, int) { return QColor(Qt::white); });
    wear(white);
    light = inTheOne();
    const int ground = qGray(m_view->grabWindow().pixel(4, 4));
    QVERIFY2(light.first > 110 && light.second < ground - 50,
             qPrintable(QStringLiteral("%1 on %2").arg(light.second).arg(ground)));

    m_view.reset();
}

void TestScreenView::turnsEachPatternBetweenTheMirrors_data() {
    QTest::addColumn<QString>("look");
    for (const char* look : {"petals", "glass", "cover", "marbling"}) {
        QTest::newRow(look) << QString::fromLatin1(look);
    }
}

// Each of the four fills the display and goes on turning while a line stands.
void TestScreenView::turnsEachPatternBetweenTheMirrors() {
    QFETCH(QString, look);

    holdStill(QStringLiteral("kaleidoscope"));
    if (!drawnAs(QStringLiteral("kaleidoscope"))) {
        QSKIP("No graphics card to draw it with.");
    }
    m_view->rootObject()->setProperty(
        "options", QVariantMap{{QStringLiteral("kaleidoscope"), QVariantMap{{QStringLiteral("look"), look}}}});

    const QImage first = jumpTo(5000);
    int lit = 0;
    for (int y = 0; y < first.height(); y += 4) {
        for (int x = 0; x < first.width(); x += 4) {
            lit += first.pixelColor(x, y).value() > 40 ? 1 : 0;
        }
    }
    const double share = 1600.0 * lit / (first.width() * first.height());
    QVERIFY2(share > 50, qPrintable(QString::number(share)));
    QVERIFY(!alike(jumpTo(5300), first));
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

// A line comes from the left or from the right as chance has it, stands in the middle of
// the display, and is gone there before the next one comes.
void TestScreenView::slidesItsLinesInFromEitherSide() {
    QList<lw::core::LyricsLine> lines;
    for (int i = 0; i < 24; ++i) {
        lines.append({3000 + 4000 * i, QStringLiteral("Another placeholder")});
    }
    m_publisher->setLyrics(lw::core::LyricsDocument::synced(lines));
    holdStill(QStringLiteral("kaleidoscope"));
    if (!drawnAs(QStringLiteral("kaleidoscope"))) {
        QSKIP("No graphics card to draw it with.");
    }
    const QSizeF room = m_view->rootObject()->size();

    // The one that is on, and what room its words take up.
    const auto turnOn = [this]() -> QQuickItem* {
        for (QQuickItem* turn : itemsNamed(m_view->rootObject(), QStringLiteral("kaleidoscopeTurn"))) {
            if (turn->property("n").toInt() == song()->property("k").toInt()) {
                return turn;
            }
        }
        return nullptr;
    };
    const auto wordsAt = [&](qint64 positionMs) {
        QRectF all;
        if (jumpTo(positionMs).isNull() || turnOn() == nullptr) {
            return all;
        }
        QList<QQuickItem*> left{turnOn()};
        while (!left.isEmpty()) {
            QQuickItem* one = left.takeLast();
            left.append(one->childItems());
            if (one->inherits("QQuickText")) {
                all |= one->mapRectToItem(m_view->rootObject(), one->boundingRect());
            }
        }
        return all;
    };

    QString sides;
    for (int line = 0; line < 24; ++line) {
        const qint64 from = 3000 + 4000 * line;
        const QRectF there = wordsAt(from + 2000);
        QVERIFY(there.left() > 0 && there.right() < room.width() && there.bottom() < room.height());
        QVERIFY2(std::abs(there.center().y() - room.height() / 2) < room.height() * 0.03,
                 qPrintable(QString::number(there.center().y())));
        QVERIFY2(std::abs(there.center().x() - room.width() / 2) < room.width() * 0.02,
                 qPrintable(QString::number(there.center().x())));

        const double off = wordsAt(from + 150).center().x() - there.center().x();
        QVERIFY2(std::abs(off) > room.width() * 0.05, qPrintable(QString::number(off)));
        sides += off > 0 ? QLatin1Char('r') : QLatin1Char('l');
    }
    QVERIFY2(sides.count(QLatin1Char('r')) > 5 && sides.count(QLatin1Char('l')) > 5, qPrintable(sides));
    QVERIFY2(!sides.contains(QLatin1String("rrr")) && !sides.contains(QLatin1String("lll")), qPrintable(sides));

    // It stays for as long as the song is paused, and otherwise goes a little before the
    // next one is there.
    const auto melted = [&](qint64 positionMs) {
        return jumpTo(positionMs).isNull() ? -1.0 : turnOn()->property("melted").toDouble();
    };
    QCOMPARE(melted(6500), 0.0);
    auto* screen = m_view->rootObject()->findChild<QQuickItem*>(QStringLiteral("screen"))->property("item").value<QObject*>();
    QVERIFY(screen->setProperty("going", 1.0));
    QTRY_COMPARE(screen->property("going").toDouble(), 1.0);
    QCOMPARE(melted(5000), 0.0);
    QVERIFY(melted(6000) > 0.2 && melted(6000) < 0.9);
    QVERIFY(melted(6600) > 0.95);
    QVERIFY(std::abs(wordsAt(6500).center().x() - room.width() / 2) < room.width() * 0.02);

    // In a picture it is there whole, whatever moment of the song it is of.
    m_view->rootObject()->setProperty("posed", true);
    QCOMPARE(melted(6500), 0.0);
    QVERIFY(std::abs(wordsAt(2700).center().x() - room.width() / 2) < room.width() * 0.02);
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

// One of the four is made of the cover: of the next one once that has come, and of a plain
// sleeve where there is none.
void TestScreenView::cutsTheCoverIntoAPattern() {
    QTemporaryDir folder;
    const auto cover = [&](const char* name, int width, const QColor& colour) {
        QImage flat(width, 300, QImage::Format_RGB32);
        flat.fill(colour);
        const QString path = folder.filePath(QString::fromLatin1(name));
        return flat.save(path) ? QUrl::fromLocalFile(path) : QUrl();
    };
    const QUrl square = cover("square.png", 300, QColor(18, 220, 192));
    const QUrl wide = cover("wide.png", 534, QColor(226, 0, 15));

    holdStill(QStringLiteral("kaleidoscope"));
    if (!drawnAs(QStringLiteral("kaleidoscope"))) {
        QSKIP("No graphics card to draw it with.");
    }
    m_view->rootObject()->setProperty(
        "options", QVariantMap{{QStringLiteral("kaleidoscope"), QVariantMap{{QStringLiteral("look"), QStringLiteral("cover")}}}});
    m_view->rootObject()->setProperty("samplePalette", QStringList{QStringLiteral("#909090"), QStringLiteral("#303030")});

    // How much of the screen is about that hue, in hundredths.
    const auto share = [this](int hue) {
        const QImage drawn = m_view->grabWindow();
        int found = 0;
        for (int y = 0; y < drawn.height(); y += 3) {
            for (int x = 0; x < drawn.width(); x += 3) {
                const QColor at = drawn.pixelColor(x, y);
                const int off = std::abs(at.hsvHue() - hue);
                found += at.hsvSaturation() > 120 && at.value() > 40 && std::min(off, 360 - off) <= 14 ? 1 : 0;
            }
        }
        return 900.0 * found / (drawn.width() * drawn.height());
    };
    const int teal = QColor(18, 220, 192).hsvHue();
    const int red = QColor(226, 0, 15).hsvHue();
    m_view->rootObject()->setProperty("sampleArt", square);
    QTRY_VERIFY2(share(teal) > 30 && share(red) < 1, qPrintable(QString::number(share(teal))));
    m_view->rootObject()->setProperty("sampleArt", wide);
    QTRY_VERIFY2(share(red) > 30 && share(teal) < 1, qPrintable(QString::number(share(red))));
    m_view->rootObject()->setProperty("sampleArt", QUrl{});
    QTRY_VERIFY(share(red) < 1 && share(teal) < 1);
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));

    // It may still have one of them open, and the folder goes first.
    m_view.reset();
}

void TestScreenView::swimsInEachOfItsLooks_data() {
    QTest::addColumn<QString>("look");
    QTest::addColumn<QSize>("shape");
    for (const char* look : {"leaves", "paper", "threads"}) {
        QTest::addRow("%s, wide", look) << QString::fromLatin1(look) << QSize(960, 540);
        QTest::addRow("%s, upright", look) << QString::fromLatin1(look) << QSize(540, 960);
    }
}

// The fish swims on while a line stands, whatever it is cut from, and stays on the
// display and off the words for the most part.
void TestScreenView::swimsInEachOfItsLooks() {
    QFETCH(QString, look);
    QFETCH(QSize, shape);

    holdStill(QStringLiteral("fish"));
    if (!drawnAs(QStringLiteral("fish"))) {
        QSKIP("No graphics card to draw it with.");
    }
    m_view->rootObject()->setSize(shape);
    m_view->rootObject()->setProperty("options", QVariantMap{{QStringLiteral("fish"), QVariantMap{{QStringLiteral("look"), look}}}});

    const QList<QQuickItem*> all = itemsNamed(m_view->rootObject(), QStringLiteral("fish"));
    QCOMPARE(all.size(), 1);
    QQuickItem* fish = all.first();
    QCOMPARE(fish->property("look").toString(), look);

    const auto at = [&](double time) {
        QPointF place;
        QMetaObject::invokeMethod(fish, "placeAt", Q_RETURN_ARG(QPointF, place), Q_ARG(qreal, time));
        return place;
    };
    for (int second = 0; second < 120; ++second) {
        const QPointF place = at(second);
        QVERIFY2(place.x() > 0 && place.x() < fish->width() && place.y() > 0 && place.y() < fish->height() * 0.78,
                 qPrintable(QStringLiteral("%1, %2 at %3").arg(place.x()).arg(place.y()).arg(second)));
    }
    const QImage first = jumpTo(4500);
    QVERIFY(!alike(jumpTo(5500), first));
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

// It bursts out with the song, is held back within three seconds and flows on slowly until
// shortly before the end, and by then it has all gone back in.
void TestScreenView::blowsForAsLongAsTheSongLasts() {
    show(QStringLiteral("smoke"));
    if (!drawnAs(QStringLiteral("smoke"))) {
        QSKIP("No graphics card to draw it with.");
    }
    m_view->rootObject()->setProperty("running", false);
    QObject* smoke = screenItem();
    const auto front = [&] { return smoke->property("front").toDouble(); };
    const auto flow = [&] { return smoke->property("flow").toDouble(); };
    for (const char* name : {"since", "front", "flow", "home", "calm"}) {
        QVERIFY(smoke->setProperty(name, 0.0));
    }

    // Never more of a step than it takes at its fastest.
    QVERIFY(blow(0, 1) < 0.03);
    QVERIFY2(front() > 0.9 && front() < 1.1, qPrintable(QString::number(front())));
    QCOMPARE(flow(), 0.0);
    QVERIFY(blow(1, 4) < 0.03);
    const double held = front();
    QVERIFY2(held > 2.7 && held < 2.8, qPrintable(QString::number(held)));

    // From here on it is the same smoke at the same size, going by.
    double last = flow();
    QVERIFY(last > 0);
    for (int second = 4; second < 32; ++second) {
        QVERIFY(blow(second, second + 1) < 0.001);
        QVERIFY2(flow() > last + 0.02 && flow() < last + 0.04, qPrintable(QStringLiteral("%1 at %2").arg(flow() - last).arg(second)));
        last = flow();
    }

    // The song is forty seconds long. In the last ones it turns and is drawn in.
    QVERIFY(blow(32, 36) < 0.001);
    QVERIFY2(flow() < last + 0.03, qPrintable(QString::number(flow() - last)));
    QVERIFY(blow(36, 38) < 0.06);
    QVERIFY2(front() < held - 0.4 && front() > 0.5, qPrintable(QString::number(front())));
    QVERIFY(blow(38, 40) < 0.06);
    QVERIFY2(front() < 0.02, qPrintable(QString::number(front())));
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::blowsOnWhereNobodyKnowsHowLongTheSongIs() {
    lw::core::TrackInfo track;
    track.title = QStringLiteral("Placeholder of no length");
    m_publisher->beginTrack(track);
    m_publisher->setLyrics(placeholderSong());
    holdStill(QStringLiteral("smoke"));
    if (!drawnAs(QStringLiteral("smoke"))) {
        QSKIP("No graphics card to draw it with.");
    }
    static_cast<void>(blow(10, 45));
    const double flow = screenItem()->property("flow").toDouble();
    QVERIFY(blow(600, 610) < 0.001);
    QVERIFY(screenItem()->property("front").toDouble() > 2.7);
    QVERIFY(screenItem()->property("flow").toDouble() > flow + 0.2);
}

// A song that was left in the middle takes its smoke with it, quickly, and the next one
// brings its own.
void TestScreenView::drawsTheSmokeInBeforeTheNextSong() {
    holdStill(QStringLiteral("smoke"));
    if (!drawnAs(QStringLiteral("smoke"))) {
        QSKIP("No graphics card to draw it with.");
    }
    // Opened while the song is paused, it is there.
    const auto front = [&] { return screenItem()->property("front").toDouble(); };
    QVERIFY(front() > 2.7);

    lw::core::TrackInfo track;
    track.title = QStringLiteral("Another Placeholder");
    track.artist = QStringLiteral("Placeholder Artist");
    track.durationMs = 60000;
    m_publisher->beginTrack(track);
    m_publisher->setLyrics(placeholderSong());
    QVERIFY(front() > 2.7);
    QVERIFY(blow(0, 0.5) < 0.12);
    QVERIFY2(front() > 0.3 && front() < 2.2, qPrintable(QString::number(front())));
    static_cast<void>(blow(0.5, 0.9));
    QVERIFY2(front() < 0.1, qPrintable(QString::number(front())));

    // It takes as long to come as any, although the song has begun.
    QVERIFY(blow(0.9, 1.9) < 0.03);
    QVERIFY2(front() > 0.8 && front() < 1.2, qPrintable(QString::number(front())));
    static_cast<void>(blow(1.9, 6));
    QVERIFY(front() > 2.7);

    // With no song at all it goes as well, and the time is there to be read.
    m_view->rootObject()->setProperty("running", true);
    m_publisher->beginTrack({});
    QTRY_VERIFY2(front() < 0.05, qPrintable(QString::number(front())));
    QVERIFY(song()->property("restText").toString().contains(QLatin1Char(':')));
    for (QQuickItem* turn : itemsNamed(m_view->rootObject(), QStringLiteral("smokeTurn"))) {
        if (turn->property("n").toInt() == song()->property("k").toInt()) {
            QTRY_COMPARE(turn->opacity(), 1.0);
        }
    }
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::blowsOnceForOneSong() {
    holdStill(QStringLiteral("smoke"));
    if (!drawnAs(QStringLiteral("smoke"))) {
        QSKIP("No graphics card to draw it with.");
    }
    lw::core::TrackInfo track;
    track.title = QStringLiteral("Placeholder Song");
    track.artist = QStringLiteral("Placeholder Artist");
    track.durationMs = 40000;

    // Told once more what is playing, nothing begins again.
    m_publisher->beginTrack(track);
    m_publisher->setLyrics(placeholderSong());
    QVERIFY(blow(6, 7) < 0.001);
}

// Going to the last seconds of the song and back again, it is drawn in and comes out at
// the speed it has: nothing is there in one picture and gone in the next.
void TestScreenView::takesNoLeapWhereTheSongDoes() {
    holdStill(QStringLiteral("smoke"));
    if (!drawnAs(QStringLiteral("smoke"))) {
        QSKIP("No graphics card to draw it with.");
    }
    static_cast<void>(blow(10, 14));
    QVERIFY(blow(39, 39.5) < 0.06);
    QVERIFY(blow(39.5, 39.9) < 0.06);
    const double drawnIn = screenItem()->property("front").toDouble();
    QVERIFY2(drawnIn < 1.0, qPrintable(QString::number(drawnIn)));
    QVERIFY(blow(12, 15) < 0.03);
    QVERIFY(screenItem()->property("front").toDouble() > 2.7);
}

void TestScreenView::goOnTo(double seconds) {
    m_publisher->setPositionMs(qRound64(seconds * 1000));
    song()->setProperty("off", 0.0);
    QMetaObject::invokeMethod(song(), "step", Q_ARG(QVariant, QVariant(0.0)));
}

void TestScreenView::bringsEveryLineFromBehindTheStatue_data() {
    QTest::addColumn<QStringList>("lines");
    QTest::addColumn<QSize>("shape");
    // Invented, and read from the left and from the right.
    const QStringList left{QStringLiteral("One line of a made up song"), QStringLiteral("Alone"),
                           QStringLiteral("and another that is a good deal longer than the one before it was"),
                           QStringLiteral("the last")};
    const QStringList right{QStringLiteral("هذا سطر للتجربة فقط"), QStringLiteral("وحيد"),
                            QStringLiteral("وهذا سطر آخر أطول قليلا من السطر الأول"), QStringLiteral("انتهى")};
    QTest::newRow("from the left, wide") << left << QSize(960, 540);
    QTest::newRow("from the left, upright") << left << QSize(540, 960);
    QTest::newRow("from the right, wide") << right << QSize(960, 540);
}

// Every word comes out from behind her, goes round to the front, stands there while its
// line is sung and goes on behind her again, and is neither there nor gone at once anywhere
// else. Lines one on the heels of another too.
void TestScreenView::bringsEveryLineFromBehindTheStatue() {
    QFETCH(QStringList, lines);
    QFETCH(QSize, shape);

    const QList<double> times{4.0, 8.0, 9.2, 13.0, 17.0};
    QList<lw::core::LyricsLine> song_;
    for (int i = 0; i < lines.size(); ++i) {
        song_.append({qRound64(times[i] * 1000), lines[i]});
    }
    song_.append({qRound64(times.last() * 1000), QString{}});
    m_publisher->setLyrics(lw::core::LyricsDocument::synced(song_));

    holdStill(QStringLiteral("statue"));
    if (!drawnAs(QStringLiteral("statue"))) {
        QSKIP("No graphics card to draw it with.");
    }
    m_view->resize(shape);
    QVERIFY(!jumpTo(2000).isNull());

    struct Word {
        double angle = 0.0;
        bool there = false;
    };
    QHash<QQuickItem*, Word> before;
    // Seen, and not only made ready.
    const auto there = [](const QQuickItem* word) { return word->isVisible() && word->opacity() > 0.5; };
    const auto angleOf = [](const QQuickItem* word) { return word->property("bent").value<QVector4D>().x(); };

    double furthest = 0.0;
    int came = 0;
    int went = 0;
    for (int frame = 0; frame <= 14 * 60; ++frame) {
        const double at = 2.0 + frame / 60.0;
        goOnTo(at);
        const QList<QQuickItem*> all = itemsNamed(m_view->rootObject(), QStringLiteral("statueWord"));
        QHash<QQuickItem*, Word> now;
        for (QQuickItem* word : all) {
            now.insert(word, {angleOf(word), there(word)});
        }
        for (auto word = now.cbegin(); word != now.cend(); ++word) {
            const bool was = before.contains(word.key()) && before[word.key()].there;
            if (was && word->there) {
                furthest = std::max(furthest, std::abs(word->angle - before[word.key()].angle));
            } else if (was != word->there && frame > 0) {
                const double angle = std::abs(was ? before[word.key()].angle : word->angle);
                QVERIFY2(angle > 2.3, qPrintable(QStringLiteral("%1 round at %2").arg(angle).arg(at)));
                ++(was ? went : came);
            }
        }
        for (auto word = before.cbegin(); word != before.cend(); ++word) {
            if (!now.contains(word.key()) && word->there) {
                QVERIFY2(std::abs(word->angle) > 2.3, qPrintable(QStringLiteral("taken away at %1").arg(at)));
                ++went;
            }
        }
        before = now;

        // Standing, the line is in front, as many words of it as it has.
        for (int i = 0; i < lines.size(); ++i) {
            const double end = times[i + 1];
            if (end - times[i] > 3 && at > times[i] + 1.4 && at < end - 1.0) {
                int words = 0;
                for (const Word& word : std::as_const(now)) {
                    words += word.there ? 1 : 0;
                    QVERIFY2(!word.there || std::abs(word.angle) < 1.45, qPrintable(QStringLiteral("%1 at %2").arg(word.angle).arg(at)));
                }
                QCOMPARE(words, lines[i].split(QLatin1Char(' ')).size());
            }
        }
    }
    QVERIFY2(furthest < 0.35, qPrintable(QString::number(furthest)));
    QVERIFY2(came > 12 && went > 12, qPrintable(QStringLiteral("%1 came and %2 went").arg(came).arg(went)));
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestScreenView::turnsTheStatueWithTheLines_data() {
    QTest::addColumn<QString>("look");
    QTest::addColumn<double>("least");
    QTest::addColumn<double>("most");
    QTest::newRow("sway") << QStringLiteral("sway") << 0.15 << 1.25;
    QTest::newRow("turn") << QStringLiteral("turn") << 1.0 << 9.0;
    QTest::newRow("still") << QStringLiteral("still") << 0.0 << 0.001;
}

// A little with every line and never at once, also where the song is moved.
void TestScreenView::turnsTheStatueWithTheLines() {
    QFETCH(QString, look);
    QFETCH(double, least);
    QFETCH(double, most);

    holdStill(QStringLiteral("statue"));
    if (!drawnAs(QStringLiteral("statue"))) {
        QSKIP("No graphics card to draw it with.");
    }
    m_view->rootObject()->setProperty(
        "options", QVariantMap{{QStringLiteral("statue"), QVariantMap{{QStringLiteral("look"), look}}}});
    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
    const QList<QQuickItem*> all = itemsNamed(m_view->rootObject(), QStringLiteral("statue"));
    QCOMPARE(all.size(), 1);
    const auto turned = [&] { return all.first()->property("turned").toDouble(); };

    goOnTo(1.0);
    double last = turned();
    double low = last;
    double high = last;
    double quickest = 0.0;
    for (int frame = 1; frame < 20 * 60; ++frame) {
        // Ten seconds in the song is moved on by as much again.
        goOnTo(1.0 + frame / 60.0 + (frame > 600 ? 10.0 : 0.0));
        const double now = turned();
        quickest = std::max(quickest, std::abs(now - last));
        low = std::min(low, now);
        high = std::max(high, now);
        last = now;
    }
    QVERIFY2(quickest < 0.035, qPrintable(QString::number(quickest)));
    QVERIFY2(high - low >= least && high - low <= most, qPrintable(QStringLiteral("%1 to %2").arg(low).arg(high)));
}

QTEST_MAIN(TestScreenView)

#include "tst_screen_view.moc"
