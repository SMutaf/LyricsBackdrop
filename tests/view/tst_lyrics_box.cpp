#include "core/enums.h"
#include "core/lyrics_document.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "view/lyrics_view_model.h"

#include <QColor>
#include <QEasingCurve>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QImage>
#include <QList>
#include <QObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QQuickWindow>
#include <QRectF>
#include <QSGRendererInterface>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QVariant>
#include <QVariantMap>

#include <algorithm>
#include <cmath>
#include <memory>

using lw::style::StyleDocument;

namespace {

constexpr int kViewWidth = 1920;
constexpr int kViewHeight = 1080;

const QString kLyrics = QStringLiteral("lyrics");

// A song that does not exist, long enough that it would not fit on a screen.
// The words are invented: a test must never carry real lyrics.
[[nodiscard]] QString placeholderSong(int lines) {
    QStringList text;
    text.reserve(lines);
    for (int number = 1; number <= lines; ++number) {
        text.append(QStringLiteral("Placeholder line number %1").arg(number));
    }
    return text.join(QLatin1Char('\n'));
}

[[nodiscard]] lw::core::LyricsDocument syncedSong(int lines) {
    QList<lw::core::LyricsLine> timed;
    timed.reserve(lines);
    for (int number = 0; number < lines; ++number) {
        timed.append({number * 2000, QStringLiteral("Placeholder line number %1").arg(number + 1)});
    }
    return lw::core::LyricsDocument::synced(timed);
}

}  // namespace

// The lyrics box, as the view actually lays it out.
//
// Unsynced lyrics are a whole song at once. Before the box they were drawn as
// one item centred on the screen, which for any real song meant words running
// off the top and the bottom and straight through the desktop's icons. These
// are the tests that say it cannot happen again, and they ask the real QML
// rather than a copy of its arithmetic.
class TestLyricsBox : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void keepsUnsyncedWordsInABoxOfItsOwn();
    void keepsTheBoxAsTallAsTheLinesAskedFor();
    void bringsTheBoxBackWhenItWouldNotFitTheScreen();
    void drawsOnlyTheLinesTheBoxHolds();

    void goesWhereverItIsNudged();
    void reachesEveryEdgeOfTheScreen_data();
    void reachesEveryEdgeOfTheScreen();
    void goesNoFurtherThanTheEdgeOfTheScreen();
    void maySpanTheWholeScreen();
    void neverGrowsTallerThanTheScreen();
    void staysInsideTheScreenAtEveryAnchor_data();
    void staysInsideTheScreenAtEveryAnchor();

    void fadesTheEdgeThatHasMoreBeyondIt();
    void leavesTheEdgeAloneWhenThereIsNothingBeyondIt();

    void readsTheEasingTheDocumentNames();
    void stopsEverythingWhenTheDesktopIsCovered();
    void givesACardNothingToHearWhileTheDesktopIsCovered();
    void runsACardsBarByTheSongAndNotByItsWords();
    void keepsACardsBarEvenWhenTheSongIsToldOfAgain();

    void blendsACardWithADesktopOfAnyColour();
    void drawsACardsShadowThinWhenAsked();
    void keepsEveryCardWholeInAPictureOfAnyShape();
    void keepsAThemeWholeInAnUprightPicture();
    void drawsOnADisplayAsFinelyAsTheDisplayDoes();

    void borrowsTheColourFromTheAlbumArtWhenAsked();
    void keepsItsOwnColourWhenThereIsNothingToBorrow();
    void keepsItsOwnColourWhenNobodyAsked();
    void drawsAnOutlineInsteadOfAShadowWhenAsked();
    void drawsNeitherWhenAskedForNeither();

private:
    void show(const StyleDocument& document);
    [[nodiscard]] QQuickItem* currentLine() const;
    [[nodiscard]] QQuickItem* root() const;
    [[nodiscard]] QQuickItem* box() const;
    [[nodiscard]] QQuickItem* column() const;
    [[nodiscard]] QList<QQuickItem*> drawnLines() const;

    std::unique_ptr<lw::state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<lw::state::InProcessStateSource> m_source;
    std::unique_ptr<lw::view::LyricsViewModel> m_model;
    std::unique_ptr<QQuickView> m_view;
};

void TestLyricsBox::init() {
    m_publisher = std::make_unique<lw::state::LyricsStatePublisher>();
    m_source = std::make_unique<lw::state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<lw::view::LyricsViewModel>(*m_source);

    // Something has to be playing for the lyrics to be on screen at all.
    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
}

void TestLyricsBox::cleanup() {
    m_view.reset();
    m_model.reset();
    m_source.reset();
    m_publisher.reset();
}

void TestLyricsBox::show(const StyleDocument& document) {
    m_publisher->setStyle(document.toJson());

    m_view = std::make_unique<QQuickView>();
    m_view->setInitialProperties(
        {{QStringLiteral("lyrics"), QVariant::fromValue(static_cast<QObject*>(m_model.get()))}});
    m_view->setResizeMode(QQuickView::SizeRootObjectToView);
    m_view->resize(kViewWidth, kViewHeight);
    m_view->setSource(QUrl(QStringLiteral("qrc:/lw/view/LyricsView.qml")));

    QVERIFY2(
        m_view->status() != QQuickView::Error,
        qPrintable(m_view->errors().isEmpty() ? QString{} : m_view->errors().first().toString()));
    m_view->show();

    QVERIFY(root() != nullptr);
    QVERIFY(box() != nullptr);
    QVERIFY(column() != nullptr);

    // Drawn once, on purpose. Laying text out and stacking it into a column
    // happens as part of drawing, so until something has been drawn there is
    // nothing to measure: every line would still be at the top of the box.
    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());

    QTRY_VERIFY(box()->height() > 0);
    QTRY_VERIFY(column()->height() > 0);
}

// The line that is the current one, which is the one drawn differently.
QQuickItem* TestLyricsBox::currentLine() const {
    for (QQuickItem* line : drawnLines()) {
        if (line->property("isActive").toBool()) {
            return line;
        }
    }
    return nullptr;
}

QQuickItem* TestLyricsBox::root() const {
    return m_view == nullptr ? nullptr : m_view->rootObject();
}

QQuickItem* TestLyricsBox::box() const {
    return root() == nullptr ? nullptr
                             : root()->findChild<QQuickItem*>(QStringLiteral("lyricsBox"));
}

QQuickItem* TestLyricsBox::column() const {
    return root() == nullptr ? nullptr
                             : root()->findChild<QQuickItem*>(QStringLiteral("lyricsColumn"));
}

QList<QQuickItem*> TestLyricsBox::drawnLines() const {
    QList<QQuickItem*> drawn;
    if (column() == nullptr) {
        return drawn;
    }

    for (QQuickItem* child : column()->childItems()) {
        // The repeater is a child of the column too, and is not a line.
        // Carrying the text is what tells one apart.
        if (child->isVisible() && child->property("lineText").isValid()) {
            drawn.append(child);
        }
    }
    return drawn;
}

void TestLyricsBox::keepsUnsyncedWordsInABoxOfItsOwn() {
    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(StyleDocument::defaults());

    const QRectF where(box()->x(), box()->y(), box()->width(), box()->height());

    // This is the bug, stated as a test: sixty lines of unsynced words used
    // to be one item taller than the screen, drawn from the middle outwards.
    // The box holds a few lines of the default type, which is well short of
    // the screen; sixty of them would be several screens tall.
    QVERIFY2(where.height() < kViewHeight * 0.75, qPrintable(QString::number(where.height())));
    QVERIFY(where.top() >= 0.0);
    QVERIFY(where.bottom() <= kViewHeight);
    QVERIFY(where.left() >= 0.0);
    QVERIFY(where.right() <= kViewWidth);

    // And whatever does not fit is cut off at the box rather than drawn
    // across the rest of the desktop.
    QVERIFY(box()->clip());
}

void TestLyricsBox::keepsTheBoxAsTallAsTheLinesAskedFor() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesAbove"), 1));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesBelow"), 1));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    const qreal three = box()->height();

    cleanup();
    init();

    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesAbove"), 4));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesBelow"), 4));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    const qreal nine = box()->height();

    // Three lines and nine lines, so the second box is about three times the
    // first. Exactly three would mean guessing the font's line height here,
    // which is the view's business and not the test's.
    QVERIFY2(nine > three * 2.5 && nine < three * 3.5,
             qPrintable(QStringLiteral("%1 then %2").arg(three).arg(nine)));
}

void TestLyricsBox::bringsTheBoxBackWhenItWouldNotFitTheScreen() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesAbove"), 12));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesBelow"), 12));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 90));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    // Twenty-five lines at ninety pixels is more than a screen holds. Asking
    // for more than there is room for gets the room there is, not a box
    // hanging off both ends.
    QVERIFY(box()->y() >= 0.0);
    QVERIFY(box()->y() + box()->height() <= kViewHeight);
}

void TestLyricsBox::drawsOnlyTheLinesTheBoxHolds() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesAbove"), 2));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesBelow"), 2));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    // Five lines in the box, and one more built so that it can fade in at the
    // edge rather than appear there. A sixty line song must not cost sixty
    // pieces of text.
    QCOMPARE(drawnLines().size(), 6);
}

// The margin is where the anchors lay the box out from, and nothing more.
// A nudge takes it past that, because where the words go is the user's
// business: the lyrics are behind the desktop's icons, which stay where
// they are and stay clickable.
void TestLyricsBox::goesWhereverItIsNudged() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("offsetX"), -0.5));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    const int margin = document.value(kLyrics, QStringLiteral("marginPx")).toInt();

    QVERIFY2(box()->x() < margin, qPrintable(QString::number(box()->x())));
}

void TestLyricsBox::reachesEveryEdgeOfTheScreen_data() {
    QTest::addColumn<QString>("anchor");
    QTest::addColumn<qreal>("offsetX");
    QTest::addColumn<qreal>("offsetY");
    QTest::addColumn<QString>("edge");

    // Anchored at one corner and nudged at the opposite one, which is the
    // longest journey the box can be asked to make.
    QTest::newRow("left to right")
        << QStringLiteral("bottomLeft") << 2.0 << 0.0 << QStringLiteral("right");
    QTest::newRow("right to left")
        << QStringLiteral("topRight") << -2.0 << 0.0 << QStringLiteral("left");
    QTest::newRow("bottom to top")
        << QStringLiteral("bottomLeft") << 0.0 << -2.0 << QStringLiteral("top");
    QTest::newRow("top to bottom")
        << QStringLiteral("topRight") << 0.0 << 2.0 << QStringLiteral("bottom");
}

// The nudge reaches as far as the screen does. It used to run out first,
// which stopped a box that still had screen left to cross.
void TestLyricsBox::reachesEveryEdgeOfTheScreen() {
    QFETCH(QString, anchor);
    QFETCH(qreal, offsetX);
    QFETCH(qreal, offsetY);
    QFETCH(QString, edge);

    StyleDocument document = StyleDocument::defaults();
    document.setValue(kLyrics, QStringLiteral("anchor"), anchor);
    QVERIFY(document.setValue(kLyrics, QStringLiteral("widthFraction"), 0.1));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("marginPx"), 48));

    if (offsetX != 0.0) {
        QVERIFY(document.setValue(kLyrics, QStringLiteral("offsetX"), offsetX));
    }
    if (offsetY != 0.0) {
        QVERIFY(document.setValue(kLyrics, QStringLiteral("offsetY"), offsetY));
    }

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    // Measured against the view as it actually came up rather than the size
    // it was asked for: a window manager may hand back a little less than
    // was asked for, and the question here is whether the box reaches the
    // edge of the screen it was given.
    if (edge == QLatin1String("right")) {
        QCOMPARE(box()->x() + box()->width(), root()->width());
    } else if (edge == QLatin1String("left")) {
        QCOMPARE(box()->x(), 0.0);
    } else if (edge == QLatin1String("top")) {
        QCOMPARE(box()->y(), 0.0);
    } else {
        QCOMPARE(box()->y() + box()->height(), root()->height());
    }
}

void TestLyricsBox::goesNoFurtherThanTheEdgeOfTheScreen() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("offsetX"), -2.0));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("offsetY"), 2.0));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    // The one place the words are no use at all is off the edge.
    QVERIFY2(box()->x() >= -0.5, qPrintable(QString::number(box()->x())));
    QVERIFY2(box()->y() >= -0.5, qPrintable(QString::number(box()->y())));
    QVERIFY2(box()->x() + box()->width() <= kViewWidth + 0.5,
             qPrintable(QString::number(box()->x() + box()->width())));
    QVERIFY2(box()->y() + box()->height() <= kViewHeight + 0.5,
             qPrintable(QString::number(box()->y() + box()->height())));
}

void TestLyricsBox::staysInsideTheScreenAtEveryAnchor_data() {
    QTest::addColumn<QString>("anchor");

    for (const QString& anchor : {QStringLiteral("topLeft"),
                                  QStringLiteral("top"),
                                  QStringLiteral("topRight"),
                                  QStringLiteral("left"),
                                  QStringLiteral("center"),
                                  QStringLiteral("right"),
                                  QStringLiteral("bottomLeft"),
                                  QStringLiteral("bottom"),
                                  QStringLiteral("bottomRight")}) {
        QTest::newRow(qPrintable(anchor)) << anchor;
    }
}

void TestLyricsBox::staysInsideTheScreenAtEveryAnchor() {
    QFETCH(QString, anchor);

    StyleDocument document = StyleDocument::defaults();

    // Not checked for a change: the middle is where a box starts, so setting
    // it there is setting it where it is.
    document.setValue(kLyrics, QStringLiteral("anchor"), anchor);

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    const int margin = document.value(kLyrics, QStringLiteral("marginPx")).toInt();

    // A box nobody has nudged sits where its anchor puts it, which is
    // inside the margin on every side.
    QVERIFY2(box()->x() >= margin, qPrintable(anchor));
    QVERIFY2(box()->x() + box()->width() <= kViewWidth - margin, qPrintable(anchor));
    QVERIFY2(box()->y() >= margin, qPrintable(anchor));
    QVERIFY2(box()->y() + box()->height() <= kViewHeight - margin, qPrintable(anchor));
}

void TestLyricsBox::fadesTheEdgeThatHasMoreBeyondIt() {
    StyleDocument document = StyleDocument::defaults();

    // No transition, so nothing is part way through an animation while the
    // opacities are being read.
    QVERIFY(document.setValue(kLyrics, QStringLiteral("transition"), QStringLiteral("none")));

    // A fade reaching across several lines, so that what is being measured is
    // the fade and not where one line happens to land in it.
    QVERIFY(document.setValue(kLyrics, QStringLiteral("edgeFadePx"), 200));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    const QList<QQuickItem*> drawn = drawnLines();
    QVERIFY(drawn.size() >= 3);

    // The song carries on past the bottom of the box, so the lines reaching
    // that edge are on their way out rather than cut in half.
    int fading = 0;
    for (QQuickItem* line : drawn) {
        const qreal opacity = line->opacity();
        QVERIFY(opacity >= 0.0 && opacity <= 1.0);
        if (opacity > 0.01 && opacity < 0.99) {
            ++fading;
        }
    }

    QStringList report;
    report.append(QStringLiteral("box %1, column %2 at %3, fadeBottom %4")
                      .arg(box()->height())
                      .arg(column()->height())
                      .arg(column()->y())
                      .arg(box()->property("fadeBottomPx").toDouble()));
    for (QQuickItem* line : drawn) {
        report.append(QStringLiteral("y %1 h %2 o %3")
                          .arg(line->y())
                          .arg(line->height())
                          .arg(line->opacity()));
    }

    QVERIFY2(fading > 0, qPrintable(report.join(QStringLiteral(" | "))));

    // And the further down, the fainter: the last line built is past the edge
    // entirely.
    QVERIFY(drawn.last()->opacity() < drawn.first()->opacity());
}

void TestLyricsBox::leavesTheEdgeAloneWhenThereIsNothingBeyondIt() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("transition"), QStringLiteral("none")));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("edgeFadePx"), 200));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    const QList<QQuickItem*> drawn = drawnLines();
    QVERIFY(!drawn.isEmpty());

    // An edge with nothing past it is not an edge to fade: the first line of
    // an unsynced song is where the words start, not a line leaving the box.
    QCOMPARE(drawn.first()->opacity(), 1.0);
}

void TestLyricsBox::readsTheEasingTheDocumentNames() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("easing"), QStringLiteral("InQuad")));

    m_publisher->setLyrics(syncedSong(20));
    show(document);

    // The view looks the curve up by the name the document holds rather than
    // matching it against a list of its own, so an easing added to the schema
    // needs no change in the QML. If that lookup ever stopped working it
    // would fall back to the default without a word.
    QCOMPARE(root()->property("easingType").toInt(), static_cast<int>(QEasingCurve::InQuad));
}

void TestLyricsBox::stopsEverythingWhenTheDesktopIsCovered() {
    m_publisher->setLyrics(syncedSong(20));
    show(StyleDocument::defaults());

    QVERIFY(root()->property("animationsEnabled").toBool());

    m_publisher->setDesktopVisible(false);

    // Animating what nobody can see is the one thing this application must
    // never spend a frame on.
    QVERIFY(!root()->property("animationsEnabled").toBool());
}

void TestLyricsBox::givesACardNothingToHearWhileTheDesktopIsCovered() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("cardStyle"), QStringLiteral("cyber")));
    m_publisher->setLyrics(syncedSong(4));
    show(StyleDocument::defaults());
    m_publisher->setStyle(document.toJson());

    QQuickItem* card = nullptr;
    QTRY_VERIFY((card = root()->property("card").value<QQuickItem*>()) != nullptr);
    const auto hears = [card] { return card->property("rhythm").value<QObject*>() != nullptr; };
    QVERIFY(hears());

    // The music is still listened to behind a window. Meters that followed it
    // would have everything drawn again for nobody.
    m_publisher->setDesktopVisible(false);
    QVERIFY(!hears());
    m_publisher->setDesktopVisible(true);
    QVERIFY(hears());
}

void TestLyricsBox::runsACardsBarByTheSongAndNotByItsWords() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("cardStyle"), QStringLiteral("palette")));

    lw::core::TrackInfo track;
    track.title = QStringLiteral("Placeholder Song");
    track.durationMs = 200000;
    m_publisher->beginTrack(track);
    m_publisher->setLyrics(syncedSong(4));
    m_publisher->setPositionMs(50000);
    m_publisher->setActiveLineIndex(0);

    // The card comes after: it sets its words its own way, in no column for
    // the rest of these tests to measure.
    show(StyleDocument::defaults());
    m_publisher->setStyle(document.toJson());

    const auto played = [this] { return root()->property("played").toDouble(); };
    QTRY_VERIFY(played() >= 0.25);
    QVERIFY(played() < 0.30);

    // It moves on with no word sung.
    const double before = played();
    QTRY_VERIFY_WITH_TIMEOUT(played() > before, 2000);

    // And a line half the words further on is no further through the song.
    m_publisher->setActiveLineIndex(2);
    QVERIFY(played() < 0.30);

    // Moved along in the song, it glides there, paused or not.
    m_publisher->setPlaybackState(lw::core::PlaybackState::Paused);
    m_publisher->setPositionMs(150000);
    QTRY_COMPARE(played(), 0.75);

    // And gets there with a player that says where it is all the while.
    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
    for (int told = 0; told < 200; ++told) {
        m_publisher->setPositionMs(40000 + told * 10);
        QTest::qWait(10);
    }
    QVERIFY2(qAbs(played() - 0.21) < 0.02, qPrintable(QString::number(played())));
}

void TestLyricsBox::keepsACardsBarEvenWhenTheSongIsToldOfAgain() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("cardStyle"), QStringLiteral("palette")));

    lw::core::TrackInfo track;
    track.title = QStringLiteral("Placeholder Song");
    track.durationMs = 200000;
    m_publisher->beginTrack(track);
    m_publisher->setLyrics(syncedSong(4));
    m_publisher->setPositionMs(50000);
    m_publisher->setActiveLineIndex(0);
    show(StyleDocument::defaults());
    m_publisher->setStyle(document.toJson());

    const auto playedMs = [this] { return root()->property("played").toDouble() * 200000; };
    QTRY_VERIFY(playedMs() >= 50000);
    QTRY_COMPARE(root()->property("playedOff").toDouble(), 0.0);

    // Under way first: the time the card took to be drawn at all, which is
    // long on a slow computer, is no hop of the bar's.
    for (int step = 0; step < 5; ++step) {
        const double stood = playedMs();
        QTRY_VERIFY(playedMs() != stood);
    }

    // Two seconds of it, with the next line begun and the player's word of
    // where it is a little ahead of the estimate, and later a little behind.
    QElapsedTimer clock;
    clock.start();
    double last = playedMs();
    qint64 lastAt = 0;
    double hop = 0;
    double back = 0;
    int told = 0;
    int moves = 0;
    while (clock.elapsed() < 2000) {
        if ((told == 0 && clock.elapsed() > 500) || (told == 1 && clock.elapsed() > 1200)) {
            m_publisher->setActiveLineIndex(told + 1);
            m_publisher->setPositionMs(m_model->positionNowMs() + (told == 0 ? 300 : -100));
            ++told;
        }
        QTest::qWait(5);
        const double now = playedMs();
        const qint64 at = clock.elapsed();
        // By how much more than the time gone by it moved, or went back. A
        // step may be late by as long as there is between two of them.
        hop = std::max(hop, now - last - static_cast<double>(at - lastAt));
        back = std::max(back, last - now);
        if (now != last) {
            ++moves;
            last = now;
            lastAt = at;
        }
    }
    QCOMPARE(told, 2);
    QVERIFY2(hop < 150, qPrintable(QStringLiteral("hopped %1 ms ahead").arg(hop)));
    QVERIFY2(back < 60, qPrintable(QStringLiteral("fell %1 ms back").arg(back)));
    QVERIFY2(moves > 60, qPrintable(QStringLiteral("moved only %1 times").arg(moves)));
}

// A black and white wallpaper has no colour to take, and a desktop without a
// picture has only its own: a card asked to blend does so on either, and is
// lit as brightly as the desktop is.
void TestLyricsBox::blendsACardWithADesktopOfAnyColour() {
    QTemporaryDir folder;
    const auto picture = [&](const char* name, const QColor& colour) {
        QImage flat(64, 40, QImage::Format_RGB32);
        flat.fill(colour);
        const QString path = folder.filePath(QString::fromLatin1(name));
        return flat.save(path) ? QUrl::fromLocalFile(path) : QUrl();
    };

    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("cardStyle"), QStringLiteral("polaroid")));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("cardBlend"), true));
    m_model->setWallpaperUrl(picture("grey.png", QColor(190, 190, 190)));
    m_publisher->setLyrics(syncedSong(4));
    m_publisher->setActiveLineIndex(0);

    // The card after, as in the tests of its bar.
    show(StyleDocument::defaults());
    m_publisher->setStyle(document.toJson());

    const auto* card = root()->property("card").value<QQuickItem*>();
    QVERIFY(card != nullptr);
    const auto light = [card] { return card->property("roomLight").value<QColor>(); };
    const auto gloom = [card] { return card->property("gloom").toReal(); };

    QVERIFY(card->property("blending").toBool());
    QVERIFY(light().alphaF() > 0.9 && light().hslSaturationF() < 0.05);
    QCOMPARE(gloom(), 0.0);
    const qreal bright = light().lightnessF();

    m_model->setWallpaperUrl(picture("dark.png", QColor(24, 24, 24)));
    QVERIFY(card->property("blending").toBool());
    QVERIFY(light().lightnessF() < bright - 0.2);
    QVERIFY(gloom() > 0.5);

    m_model->setWallpaperUrl(QUrl{});
    m_model->setDesktopColor(QColor(30, 60, 160));
    QVERIFY(card->property("blending").toBool());
    QVERIFY(std::abs(light().hslHueF() - QColor(30, 60, 160).hslHueF()) < 0.02);

    // It may still have one of the pictures open, and the folder goes first.
    m_view.reset();
}

// The thin shadow is the soft one made fainter and a close one with it; a card
// as it comes has the soft one alone.
void TestLyricsBox::drawsACardsShadowThinWhenAsked() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("cardStyle"), QStringLiteral("player")));
    m_publisher->setLyrics(syncedSong(4));
    m_publisher->setActiveLineIndex(0);
    show(StyleDocument::defaults());
    m_publisher->setStyle(document.toJson());

    const auto* card = root()->property("card").value<QQuickItem*>();
    QVERIFY(card != nullptr);
    // The shadows are made once the card has settled at its size.
    const auto close = [card] {
        QList<QQuickItem*> left = card->childItems();
        while (!left.isEmpty()) {
            QQuickItem* item = left.takeFirst();
            if (item->objectName() == QStringLiteral("closeShadow")) {
                return item;
            }
            left += item->childItems();
        }
        return static_cast<QQuickItem*>(nullptr);
    };
    QTRY_VERIFY(close() != nullptr);
    QVERIFY(!card->property("thinShadow").toBool());
    QVERIFY(!close()->isVisible());

    QVERIFY(document.setValue(kLyrics, QStringLiteral("cardThinShadow"), true));
    m_publisher->setStyle(document.toJson());
    QVERIFY(card->property("thinShadow").toBool());
    QTRY_VERIFY(close() != nullptr && close()->isVisible());
}

// In a picture to be shared a card is in the middle, all of it inside and as
// large as it goes, wherever on the desktop it was and however small.
void TestLyricsBox::keepsEveryCardWholeInAPictureOfAnyShape() {
    m_publisher->setLyrics(syncedSong(4));
    m_publisher->setActiveLineIndex(1);
    show(StyleDocument::defaults());
    root()->setProperty("posed", true);

    // Where a card goes is known before it is there, and thirty of them take
    // their time to be made.
    m_publisher->setLyricsVisible(false);
    QTRY_COMPARE(root()->property("presence").toReal(), 0.0);

    const auto* layer = lw::style::styleSchema().layer(kLyrics);
    QVERIFY(layer != nullptr);
    const QStringList looks = layer->property(QStringLiteral("cardStyle"))->options;
    int seen = 0;
    for (const QString& look : looks) {
        if (look == QLatin1String("none")) {
            continue;
        }
        StyleDocument document = StyleDocument::defaults();
        QVERIFY(document.setValue(kLyrics, QStringLiteral("cardStyle"), look));
        QVERIFY(document.setValue(kLyrics, QStringLiteral("cardSize"), 0.2));
        QVERIFY(document.setValue(kLyrics, QStringLiteral("anchor"), QStringLiteral("bottomRight")));
        m_publisher->setStyle(document.toJson());

        for (const QSizeF& shape : {QSizeF(1080, 1080), QSizeF(1080, 1920), QSizeF(1920, 1080)}) {
            root()->setSize(shape);
            const QRectF card(root()->property("outerX").toReal(),
                              root()->property("outerY").toReal(),
                              root()->property("outerWidth").toReal(),
                              root()->property("outerHeight").toReal());
            const QString where = QStringLiteral("%1 in %2 x %3: %4, %5, %6 x %7")
                                      .arg(look)
                                      .arg(shape.width())
                                      .arg(shape.height())
                                      .arg(card.x())
                                      .arg(card.y())
                                      .arg(card.width())
                                      .arg(card.height());
            const QRectF picture(QPointF(0, 0), shape);
            QVERIFY2(picture.contains(card), qPrintable(where));
            QVERIFY2((card.center() - picture.center()).manhattanLength() < 2.0, qPrintable(where));
            QVERIFY2(card.width() > shape.width() * 0.85 || card.height() > shape.height() * 0.7,
                     qPrintable(where));

            // A story has other things over its two ends, about a seventh of it each.
            if (shape.height() > shape.width()) {
                QVERIFY2(card.top() >= shape.height() * 0.139 && card.bottom() <= shape.height() * 0.861,
                         qPrintable(where));
            }
        }
        ++seen;
    }
    QVERIFY(seen > 25);
}

void TestLyricsBox::keepsAThemeWholeInAnUprightPicture() {
    // The words nearly as wide as the picture, which on a screen would be
    // half of it.
    m_publisher->setLyrics(syncedSong(4));
    m_publisher->setActiveLineIndex(1);
    show(StyleDocument::defaults());
    root()->setSize({1080, 1920});
    const qreal before = box()->width();
    QVERIFY(before < 1080 * 0.7);
    root()->setProperty("posed", true);
    QVERIFY(box()->width() > 1080 * 0.8);
    QVERIFY(box()->width() < 1080 * 0.95);

    // And a thing standing at the side of the screen inside it.
    StyleDocument document = StyleDocument::defaults();
    const QString device = document.addElement(QStringLiteral("spectrumDevice"));
    QVERIFY(!device.isEmpty());
    QVERIFY(document.setValue(device, QStringLiteral("x"), 0.8));
    QVERIFY(document.setValue(device, QStringLiteral("size"), 0.25));
    m_publisher->setStyle(document.toJson());

    // Made by a list, whose rows are children of the view only as items.
    QQuickItem* shown = nullptr;
    QList<QQuickItem*> left{root()};
    while (!left.isEmpty() && shown == nullptr) {
        QQuickItem* one = left.takeLast();
        shown = one->objectName() == QLatin1String("spectrumDevice") && one->width() > 0 ? one : nullptr;
        left.append(one->childItems());
    }
    QVERIFY(shown != nullptr);
    QVERIFY(shown->x() > 0 && shown->x() + shown->width() < 1080);

    // On a screen it goes by the width, where that is the short side: the same
    // share of it as on any other, and no longer over the edge.
    root()->setProperty("posed", false);
    QCOMPARE(shown->height(), 0.25 * 1080 * 9 / 16);
    QVERIFY(shown->x() + shown->width() < 1080);

    // Where it stands there is the user's business, over the edge included.
    QVERIFY(document.setValue(device, QStringLiteral("x"), 0.95));
    m_publisher->setStyle(document.toJson());
    QTRY_VERIFY(shown->x() + shown->width() > 1080);
}

// What a card asks of a picture is what it has always asked of a display, and
// in a window the two are the same number.
void TestLyricsBox::drawsOnADisplayAsFinelyAsTheDisplayDoes() {
    m_publisher->setLyrics(syncedSong(4));
    show(StyleDocument::defaults());

    QQmlComponent component(m_view->engine());
    component.setData("import QtQuick\nimport lw.view\n"
                      "Item { property real asked: Pixels.ratio\n"
                      "       property real told: Screen.devicePixelRatio }",
                      QUrl());
    const std::unique_ptr<QObject> made(component.create());
    auto* item = qobject_cast<QQuickItem*>(made.get());
    QVERIFY2(item != nullptr, qPrintable(component.errorString()));
    item->setParentItem(root());

    QCOMPARE(item->property("asked").toReal(), m_view->effectiveDevicePixelRatio());
    QCOMPARE(item->property("asked").toReal(), item->property("told").toReal());
}

void TestLyricsBox::borrowsTheColourFromTheAlbumArtWhenAsked() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("useAlbumArtColor"), true));

    m_publisher->setLyrics(syncedSong(20));
    m_publisher->setActiveLineIndex(4);
    m_publisher->setAccentColor(QStringLiteral("#c04030"));
    show(document);

    QQuickItem* line = currentLine();
    QVERIFY(line != nullptr);

    QQuickItem* label = line->findChild<QQuickItem*>(QStringLiteral("lineLabel"));
    QVERIFY(label != nullptr);

    QCOMPARE(label->property("color").value<QColor>(), QColor(0xc0, 0x40, 0x30));
}

void TestLyricsBox::keepsItsOwnColourWhenThereIsNothingToBorrow() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("useAlbumArtColor"), true));

    m_publisher->setLyrics(syncedSong(20));
    m_publisher->setActiveLineIndex(4);
    show(document);

    QQuickItem* label = currentLine()->findChild<QQuickItem*>(QStringLiteral("lineLabel"));
    QVERIFY(label != nullptr);

    // Asking for a colour from a cover that is not there, or that had no
    // colour worth taking, leaves the style's own rather than nothing.
    QCOMPARE(label->property("color").value<QColor>(), QColor(0xff, 0xff, 0xff));
}

void TestLyricsBox::keepsItsOwnColourWhenNobodyAsked() {
    m_publisher->setLyrics(syncedSong(20));
    m_publisher->setActiveLineIndex(4);
    m_publisher->setAccentColor(QStringLiteral("#c04030"));
    show(StyleDocument::defaults());

    QQuickItem* label = currentLine()->findChild<QQuickItem*>(QStringLiteral("lineLabel"));
    QVERIFY(label != nullptr);

    // There is a colour to borrow and the document did not ask for it.
    QCOMPARE(label->property("color").value<QColor>(), QColor(0xff, 0xff, 0xff));
}

void TestLyricsBox::drawsAnOutlineInsteadOfAShadowWhenAsked() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("textEffect"), QStringLiteral("outline")));

    m_publisher->setLyrics(syncedSong(20));
    m_publisher->setActiveLineIndex(4);
    show(document);

    QQuickItem* line = currentLine();
    QVERIFY(line != nullptr);

    QQuickItem* label = line->findChild<QQuickItem*>(QStringLiteral("lineLabel"));
    QQuickItem* shadow = line->findChild<QQuickItem*>(QStringLiteral("lineShadow"));
    QVERIFY(label != nullptr);
    QVERIFY(shadow != nullptr);

    // One or the other, never both: a shadow behind an outline is a mess.
    QCOMPARE(label->property("style").toInt(), 1);
    QVERIFY(!shadow->isVisible());
}

void TestLyricsBox::drawsNeitherWhenAskedForNeither() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("textEffect"), QStringLiteral("none")));

    m_publisher->setLyrics(syncedSong(20));
    m_publisher->setActiveLineIndex(4);
    show(document);

    QQuickItem* line = currentLine();
    QVERIFY(line != nullptr);

    QCOMPARE(line->findChild<QQuickItem*>(QStringLiteral("lineLabel"))->property("style").toInt(),
             0);
    QVERIFY(!line->findChild<QQuickItem*>(QStringLiteral("lineShadow"))->isVisible());
}

// The box is sized by its handles in the preview, and the widest it can be
// asked for is the whole screen. It gets the whole screen.
void TestLyricsBox::maySpanTheWholeScreen() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("widthFraction"), 1.0));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    QCOMPARE(box()->width(), static_cast<qreal>(kViewWidth));
    QCOMPARE(box()->x(), 0.0);
}

void TestLyricsBox::neverGrowsTallerThanTheScreen() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesAbove"), 12));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("linesBelow"), 12));
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 64));

    m_publisher->setLyrics(lw::core::LyricsDocument::plain(placeholderSong(60)));
    show(document);

    // Twenty-five lines of sixty-four pixels do not fit on any screen this
    // runs on, and a box taller than the screen has lines nobody can read.
    QVERIFY2(box()->y() >= -0.5, qPrintable(QString::number(box()->y())));
    QVERIFY2(box()->y() + box()->height() <= kViewHeight + 0.5,
             qPrintable(QString::number(box()->y() + box()->height())));
}

// Not QTEST_MAIN: the renderer has to be chosen before any window exists.
// The software one draws without a graphics device, which is what lets this
// test measure a real layout on a machine with no display.
int main(int argc, char* argv[]) {
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    QGuiApplication app(argc, argv);
    QGuiApplication::setAttribute(Qt::AA_Use96Dpi, true);

    TestLyricsBox test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_lyrics_box.moc"
