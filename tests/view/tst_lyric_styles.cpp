#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/track_info.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

#include <QImage>
#include <QQmlProperty>
#include <QRectF>
#include <QVariantMap>
#include <QList>
#include <QObject>
#include <QColor>
#include <QQuickItem>
#include <QQuickView>
#include <QSGRendererInterface>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QUrl>
#include <QVariant>

#include <algorithm>
#include <memory>

using lw::style::StyleDocument;

namespace {

constexpr int kViewWidth = 1280;
constexpr int kViewHeight = 720;

const QString kLyrics = QStringLiteral("lyrics");
const QString kStyleKey = QStringLiteral("lyricStyle");

// Invented lines, never anybody's lyrics.
[[nodiscard]] lw::core::LyricsDocument placeholderSong() {
    return lw::core::LyricsDocument::synced({
        {0, QStringLiteral("First line of the placeholder song")},
        {2000, QStringLiteral("Second line, a little longer than the one before it")},
        {4000, QStringLiteral("Third line")},
    });
}

// Lines made to be hard to fit: one long word, and one line long enough to
// need several rows wherever the box is narrow. Invented, like the rest.
[[nodiscard]] lw::core::LyricsDocument awkwardSong() {
    return lw::core::LyricsDocument::synced({
        {0, QStringLiteral("Over the quiet harbour lights")},
        {2000, QStringLiteral("Wandering through electromagnetic avenues tonight, singing everything we remember")},
        {4000, QStringLiteral("Third line")},
    });
}

// The same song saying when each of its words is sung: evenly through the
// most of its line.
[[nodiscard]] lw::core::LyricsDocument wordTimed(const lw::core::LyricsDocument& song) {
    QList<lw::core::LyricsLine> lines = song.lines();
    for (lw::core::LyricsLine& line : lines) {
        const QStringList words = line.text.split(QLatin1Char(' '));
        const qint64 each = 1500 / words.size();
        for (int i = 0; i < words.size(); ++i) {
            line.words.append({line.timeMs + i * each, line.timeMs + (i + 1) * each, words.at(i)});
        }
    }
    return lw::core::LyricsDocument::synced(lines);
}

// The song a style is shown with. One that follows the words goes by where
// the song is, and is on its way to the next line before that starts: its
// second line has time left when it is looked at.
[[nodiscard]] lw::core::LyricsDocument songFor(const QString& style, const lw::core::LyricsDocument& song,
                                               bool timed) {
    if (!lw::style::lyricStyleFollowsWords(style)) {
        return song;
    }
    QList<lw::core::LyricsLine> lines = song.lines();
    lines.last().timeMs = 12000;
    const lw::core::LyricsDocument longer = lw::core::LyricsDocument::synced(lines);
    return timed ? wordTimed(longer) : longer;
}

// The line being sung in that song.
const QString kAwkwardLine =
    QStringLiteral("Wandering through electromagnetic avenues tonight, singing everything we remember");

// The sizes a box is dragged to in the settings, from a sliver to the whole
// screen, with the type from small to very large.
struct BoxSize {
    const char* name;
    double widthFraction;
    int fontSizePx;
    int linesAbove;
    int linesBelow;
};

constexpr BoxSize kBoxSizes[] = {
    {"usual", 0.62, 48, 3, 4},
    {"narrow", 0.15, 48, 3, 4},
    {"narrow-short", 0.2, 48, 0, 0},
    {"short", 0.62, 48, 0, 0},
    {"large-type", 0.62, 120, 1, 1},
    {"narrow-large-type", 0.3, 110, 0, 0},
    {"wide-short", 1.0, 72, 0, 0},
    {"small-type", 0.4, 14, 1, 1},
};

[[nodiscard]] QStringList everyStyle() {
    const lw::style::LayerSchema* layer =
        lw::style::styleSchema().layer(QString::fromUtf8(lw::style::kLyricsLayerId));
    if (layer == nullptr) {
        return {};
    }

    const lw::style::PropertySpec* spec = layer->property(kStyleKey);
    QStringList styles = spec == nullptr ? QStringList{} : spec->options;
    // No words is a style too, and draws none: it has a test of its own.
    styles.removeAll(QStringLiteral("none"));
    return styles;
}

}  // namespace

// The lyric styles: every one the schema offers draws the words, and lyrics
// with no timing fall back to the one style that needs none.
//
// A style is a QML file found by its id, so the thing most likely to go wrong
// is a style the schema offers and the view cannot find. That is one line in
// two places, which is exactly what a test is for.
class TestLyricStyles : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void everyStyleTheSchemaOffersDrawsTheWords_data();
    void everyStyleTheSchemaOffersDrawsTheWords();

    void fallsBackToTheListForLyricsWithNoTiming_data();
    void fallsBackToTheListForLyricsWithNoTiming();

    void drawsNoWordsForNoLyrics();

    void leavesReadWordsBareWhenTheDesktopIsSeenAgain();

    void goesByTheLineWhereToldTo_data();
    void goesByTheLineWhereToldTo();

    void keepsACardAsItIsWithNoWordsChosen_data();
    void keepsACardAsItIsWithNoWordsChosen();

    void showsASampleCoverOnlyOnTheCardOfASongWithout();

    void keepsCutOutLettersApartFromTheirPlate_data();
    void keepsCutOutLettersApartFromTheirPlate();

    void keepsTheWordsInsideTheBox_data();
    void keepsTheWordsInsideTheBox();

    void cutsNoLetterAtAnySize_data();
    void cutsNoLetterAtAnySize();

private:
    void show(const QString& style, bool synced = true, const QVariantMap& values = {},
              const lw::core::LyricsDocument& song = placeholderSong());
    [[nodiscard]] QQuickItem* box() const;
    [[nodiscard]] QList<QQuickItem*> labels() const;
    [[nodiscard]] QStringList drawnText() const;

    std::unique_ptr<lw::state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<lw::state::InProcessStateSource> m_source;
    std::unique_ptr<lw::view::LyricsViewModel> m_model;
    std::unique_ptr<QQuickView> m_view;
};

void TestLyricStyles::initTestCase() {
    lw::view::registerQmlTypes();

    // A style the schema offers and nobody wrote would make every row of
    // this test pass by not being there.
    QVERIFY2(everyStyle().size() >= 7, qPrintable(everyStyle().join(QLatin1Char(','))));
}

void TestLyricStyles::init() {
    m_publisher = std::make_unique<lw::state::LyricsStatePublisher>();
    m_source = std::make_unique<lw::state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<lw::view::LyricsViewModel>(*m_source);
    // Where Windows shows animations, a style slides or types its words in,
    // and what is measured here is where they come to stand.
    m_model->pinReduceMotion(true);

    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
}

void TestLyricStyles::cleanup() {
    m_view.reset();
    m_model.reset();
    m_source.reset();
    m_publisher.reset();
}

void TestLyricStyles::show(const QString& style, bool synced, const QVariantMap& values,
                           const lw::core::LyricsDocument& song) {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, kStyleKey, style) || style == QStringLiteral("list"));
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
        // False when the value is already the default, which is fine.
        document.setValue(kLyrics, it.key(), it.value());
        QVERIFY2(qAbs(document.resolved(kLyrics).value(it.key()).toDouble() - it.value().toDouble()) < 1e-6,
                 qPrintable(it.key()));
    }

    if (synced) {
        m_publisher->setLyrics(song);

        // Most of the way through the second line, so that a style which
        // draws the words as they arrive has drawn nearly all of them.
        m_publisher->setPositionMs(3800);
        m_publisher->setActiveLineIndex(1);
    } else {
        m_publisher->setLyrics(lw::core::LyricsDocument::plain(
            QStringLiteral("First line of the placeholder song\nSecond line")));
    }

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

    // Laying text out happens as part of drawing, so until something has
    // been drawn there is nothing to measure.
    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());

    QVERIFY(box() != nullptr);
    QTRY_VERIFY(box()->height() > 0);
    QTRY_VERIFY(!labels().isEmpty());
}

QQuickItem* TestLyricStyles::box() const {
    QQuickItem* root = m_view == nullptr ? nullptr : m_view->rootObject();
    return root == nullptr ? nullptr : root->findChild<QQuickItem*>(QStringLiteral("lyricsBox"));
}

// Down the drawn tree rather than the object tree: a delegate's parent is
// the item it is drawn in, which is not always the object that owns it.
void collect(QQuickItem* item, const QString& name, QList<QQuickItem*>& found) {
    if (item == nullptr) {
        return;
    }

    if (item->objectName() == name) {
        found.append(item);
    }

    for (QQuickItem* child : item->childItems()) {
        collect(child, name, found);
    }
}

QList<QQuickItem*> TestLyricStyles::labels() const {
    QList<QQuickItem*> found;
    collect(box(), QStringLiteral("lineLabel"), found);
    return found;
}

QStringList TestLyricStyles::drawnText() const {
    QStringList drawn;
    for (QQuickItem* label : labels()) {
        if (label->isVisible()) {
            drawn.append(label->property("text").toString());
        }
    }
    return drawn;
}

void TestLyricStyles::everyStyleTheSchemaOffersDrawsTheWords_data() {
    QTest::addColumn<QString>("style");
    QTest::addColumn<bool>("timed");

    for (const QString& style : everyStyle()) {
        QTest::newRow(qPrintable(style)) << style << false;
        if (lw::style::lyricStyleFollowsWords(style)) {
            QTest::newRow(qPrintable(style + QLatin1String("/words"))) << style << true;
        }
    }
}

void TestLyricStyles::everyStyleTheSchemaOffersDrawsTheWords() {
    QFETCH(QString, style);
    QFETCH(bool, timed);

    show(style, true, {}, songFor(style, placeholderSong(), timed));

    // Whatever the style does with them, the words of the line being sung
    // are on screen. A style whose file is missing draws nothing at all,
    // which is what this is here to catch. One may set it in capitals or
    // letter by letter, and one that has a single word at a time in front is
    // at the last of them.
    const QStringList drawn = drawnText();
    QVERIFY2(!drawn.isEmpty(), qPrintable(style));

    const QString all = drawn.join(QString{}).remove(QLatin1Char(' '));
    const bool sawTheLine = all.contains(QStringLiteral("Second"), Qt::CaseInsensitive) ||
                            all.contains(QStringLiteral("longer"), Qt::CaseInsensitive) ||
                            (timed && all.contains(QStringLiteral("beforeit"), Qt::CaseInsensitive));

    QVERIFY2(sawTheLine, qPrintable(style + QLatin1String(": ") + drawn.join(QLatin1Char('|'))));
}

void TestLyricStyles::goesByTheLineWhereToldTo_data() {
    QTest::addColumn<QString>("style");
    for (const QString& style : everyStyle()) {
        if (lw::style::lyricStyleFollowsWords(style)) {
            QTest::newRow(qPrintable(style)) << style;
        }
    }
}

// As if nobody knew when its words are sung, and back again without the style being
// chosen anew.
void TestLyricStyles::goesByTheLineWhereToldTo() {
    QFETCH(QString, style);
    const QString byWord = QStringLiteral("wordByWord");
    show(style, true, {{byWord, false}}, songFor(style, placeholderSong(), true));

    const auto timed = [this]() {
        QList<bool> found;
        QList<QQuickItem*> left{m_view->rootObject()};
        while (!left.isEmpty()) {
            const QQuickItem* item = left.takeLast();
            if (item->property("byLine").isValid()) {
                for (const QVariant& line : item->property("lines").toList()) {
                    found.append(line.toMap().value(QStringLiteral("timed")).toBool());
                }
            }
            left.append(item->childItems());
        }
        return found;
    };
    QVERIFY(!timed().isEmpty());
    QVERIFY(!timed().contains(true));
    QVERIFY(!drawnText().isEmpty());

    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, kStyleKey, style));
    m_publisher->setStyle(document.toJson());
    QTRY_VERIFY(!timed().isEmpty() && !timed().contains(false));
}

void TestLyricStyles::drawsNoWordsForNoLyrics() {
    // Offered, first, and drawing nothing: the theme alone on screen.
    const lw::style::LayerSchema* layer =
        lw::style::styleSchema().layer(QString::fromUtf8(lw::style::kLyricsLayerId));
    QVERIFY(layer != nullptr);
    const lw::style::PropertySpec* spec = layer->property(kStyleKey);
    QVERIFY(spec != nullptr);
    QCOMPARE(spec->options.value(0), QStringLiteral("none"));

    show(QStringLiteral("none"));
    QVERIFY2(drawnText().isEmpty(), qPrintable(drawnText().join(QLatin1Char('|'))));
}

void TestLyricStyles::leavesReadWordsBareWhenTheDesktopIsSeenAgain() {
    show(QStringLiteral("redacted"));

    const auto bars = [this] {
        QList<QQuickItem*> found;
        collect(box(), QStringLiteral("redactionBar"), found);
        return found;
    };
    const auto allGone = [&bars] {
        const QList<QQuickItem*> found = bars();
        return !found.isEmpty() && std::all_of(found.cbegin(), found.cend(), [](QQuickItem* bar) {
            return bar->opacity() < 0.01;
        });
    };
    QTRY_VERIFY(allGone());

    // The next line comes while nobody can see it, and is half sung by the
    // time somebody can. Its bars were pulled off long ago.
    m_publisher->setDesktopVisible(false);
    m_publisher->setActiveLineIndex(0);
    QVERIFY(allGone());
    m_publisher->setDesktopVisible(true);
    QVERIFY(allGone());

    // One that comes now is under them.
    m_publisher->setActiveLineIndex(1);
    QVERIFY(!allGone());
}

void TestLyricStyles::keepsACardAsItIsWithNoWordsChosen_data() {
    QTest::addColumn<QString>("card");

    const lw::style::LayerSchema* layer =
        lw::style::styleSchema().layer(QString::fromUtf8(lw::style::kLyricsLayerId));
    QStringList cards = layer->property(QStringLiteral("cardStyle"))->options;
    cards.removeAll(QStringLiteral("none"));
    for (const QString& card : cards) {
        QTest::newRow(qPrintable(card)) << card;
    }
}

// A card has words of its own in it. What is chosen for the ones on the
// wallpaper, none of them included, takes nothing off it.
void TestLyricStyles::keepsACardAsItIsWithNoWordsChosen() {
    QFETCH(QString, card);

    lw::core::TrackInfo track;
    track.title = QStringLiteral("Quiet Harbour");
    track.artist = QStringLiteral("Somebody");
    m_publisher->beginTrack(track);
    show(QStringLiteral("list"));

    const auto wear = [this, &card](const QString& style) {
        StyleDocument document = StyleDocument::defaults();
        document.setValue(kLyrics, QStringLiteral("cardStyle"), card);
        document.setValue(kLyrics, kStyleKey, style);
        m_publisher->setStyle(document.toJson());
    };
    const auto shownCard = [this]() -> QQuickItem* {
        QList<QQuickItem*> found;
        collect(m_view->rootObject(), QStringLiteral("lyricCard"), found);
        return found.size() == 1 && found.first()->isVisible() && found.first()->opacity() > 0.99
                   ? found.first()
                   : nullptr;
    };
    // Every text there is in the view, the card's own too.
    const auto sung = [this] {
        QStringList words;
        QList<QQuickItem*> left = {m_view->rootObject()};
        while (!left.isEmpty()) {
            const QQuickItem* item = left.takeLast();
            const QString text = item->property("text").toString();
            if (item->isVisible() && (text.contains(QStringLiteral("line"), Qt::CaseInsensitive) ||
                                      text.contains(QStringLiteral("longer"), Qt::CaseInsensitive))) {
                words.append(text.left(60));
            }
            left.append(item->childItems());
        }
        return words;
    };

    const auto asSet = [](const QStringList& words) { return QSet<QString>(words.cbegin(), words.cend()); };

    wear(QStringLiteral("list"));
    QTRY_VERIFY(shownCard() != nullptr);
    QTRY_VERIFY(!sung().isEmpty());
    // Past the words arriving in it. One of them hides them for a moment as it opens.
    QSet<QString> before;
    const auto settled = [&] {
        before = asSet(sung());
        QTest::qWait(300);
        return !before.isEmpty() && asSet(sung()) == before;
    };
    QTRY_VERIFY(settled());

    wear(QStringLiteral("none"));
    QTest::qWait(300);
    QVERIFY(shownCard() != nullptr);
    QTRY_COMPARE(asSet(sung()), before);

    // Without the card there are none.
    card = QStringLiteral("none");
    wear(QStringLiteral("none"));
    QTRY_VERIFY(shownCard() == nullptr);
    QTRY_VERIFY2(sung().isEmpty(), qPrintable(sung().join(QLatin1Char('|'))));

    // The card is taken out at once and deleted a step later: it has to be
    // gone before the window it was in is, or Qt reaches for what has been.
    QTest::qWait(50);
}

void TestLyricStyles::showsASampleCoverOnlyOnTheCardOfASongWithout() {
    show(QStringLiteral("list"));
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("cardStyle"), QStringLiteral("glass")));
    m_publisher->setAccentColor(QStringLiteral("#ff0000"));
    m_publisher->setStyle(document.toJson());

    const auto card = [this] {
        QList<QQuickItem*> found;
        collect(m_view->rootObject(), QStringLiteral("lyricCard"), found);
        return found.value(0);
    };
    QTRY_VERIFY(card() != nullptr);

    // The desktop names no sample, and a song without a cover has none.
    QVERIFY(card()->property("artwork").toUrl().isEmpty());
    QCOMPARE(card()->property("accent").value<QColor>(), QColor(Qt::red));

    // The window does, and the card is in its colours and not the song's.
    const QUrl sample(QStringLiteral("file:///sample.png"));
    m_view->rootObject()->setProperty("samplePalette", QStringList{QStringLiteral("#f4f4f4")});
    m_view->rootObject()->setProperty("sampleArt", sample);
    QCOMPARE(card()->property("artwork").toUrl(), sample);
    QCOMPARE(card()->property("palette").toList().size(), 1);
    QCOMPARE(card()->property("accent").value<QColor>().alpha(), 0);

    // A song with one shows its own.
    m_publisher->setArtworkPath(QStringLiteral("C:/no-such-cover.png"));
    QTRY_VERIFY(card()->property("artwork").toUrl().toString().contains(QStringLiteral("no-such-cover")));
    QCOMPARE(card()->property("accent").value<QColor>(), QColor(Qt::red));
}

void TestLyricStyles::keepsCutOutLettersApartFromTheirPlate_data() {
    QTest::addColumn<QColor>("desktop");
    QTest::addColumn<QColor>("plate");

    const QColor dark(QStringLiteral("#0b0b0b"));
    const QColor light(QStringLiteral("#f4f1ea"));
    QTest::newRow("black desktop") << QColor(Qt::black) << dark;
    QTest::newRow("navy desktop") << QColor(0, 0, 60) << dark;
    QTest::newRow("grey desktop") << QColor(120, 120, 120) << dark;
    QTest::newRow("white desktop") << QColor(Qt::white) << dark;
    QTest::newRow("white desktop, light plate") << QColor(Qt::white) << light;
    QTest::newRow("black desktop, light plate") << QColor(Qt::black) << light;
}

void TestLyricStyles::keepsCutOutLettersApartFromTheirPlate() {
    QFETCH(QColor, desktop);
    QFETCH(QColor, plate);

    m_model->setDesktopColor(desktop);
    show(QStringLiteral("cutout"));
    if (!QSGRendererInterface::isApiRhiBased(m_view->rendererInterface()->graphicsApi())) {
        QSKIP("the windows are cut by the graphics card");
    }

    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, kStyleKey, QStringLiteral("cutout")));
    document.setValue(kLyrics, QStringLiteral("panelColor"), plate);
    m_publisher->setStyle(document.toJson());

    // The brightest and the darkest there is on the plate are its letters and
    // itself, whichever is which.
    const auto apart = [this] {
        QQuickItem* label = labels().value(0);
        if (label == nullptr) {
            return 0.0;
        }
        const QRectF where = label->mapRectToScene(label->boundingRect());
        const QImage drawn = m_view->grabWindow();
        const qreal scale = m_view->effectiveDevicePixelRatio();
        double lightest = 0.0;
        double darkest = 1.0;
        for (int y = qRound(where.top() * scale); y < qRound(where.bottom() * scale); ++y) {
            for (int x = qRound(where.left() * scale); x < qRound(where.right() * scale); ++x) {
                const double grey = qGray(drawn.pixel(x, y)) / 255.0;
                lightest = qMax(lightest, grey);
                darkest = qMin(darkest, grey);
            }
        }
        return lightest - darkest;
    };
    QTRY_VERIFY2(apart() > 0.4, qPrintable(QString::number(apart())));
}

void TestLyricStyles::fallsBackToTheListForLyricsWithNoTiming_data() {
    QTest::addColumn<QString>("style");

    for (const QString& style : everyStyle()) {
        QTest::newRow(qPrintable(style)) << style;
    }
}

void TestLyricStyles::fallsBackToTheListForLyricsWithNoTiming() {
    QFETCH(QString, style);

    show(style, false);

    // Nothing says when a word of a plain file is sung, so every style but
    // the list would be drawing a guess. They fall back instead, which is
    // the list: every line of the song, not just one.
    const QStringList drawn = drawnText();
    QVERIFY2(drawn.size() >= 2,
             qPrintable(style + QLatin1String(": ") + QString::number(drawn.size())));
    QVERIFY(drawn.first().contains(QStringLiteral("First line")));
}

void TestLyricStyles::keepsTheWordsInsideTheBox_data() {
    everyStyleTheSchemaOffersDrawsTheWords_data();
}

void TestLyricStyles::keepsTheWordsInsideTheBox() {
    QFETCH(QString, style);
    QFETCH(bool, timed);

    show(style, true, {}, songFor(style, placeholderSong(), timed));

    // The box is where the words live, whatever is drawing them: a style
    // that laid its words out past the box would be drawing over whatever
    // the theme put there.
    for (QQuickItem* label : labels()) {
        if (!label->isVisible()) {
            continue;
        }

        const QPointF topLeft = label->mapToItem(box(), QPointF(0, 0));

        QVERIFY2(topLeft.x() > -1.0 && topLeft.x() < box()->width(),
                 qPrintable(style + QLatin1String(": x ") + QString::number(topLeft.x())));
        QVERIFY2(topLeft.y() > -box()->height() && topLeft.y() < box()->height() * 2,
                 qPrintable(style + QLatin1String(": y ") + QString::number(topLeft.y())));
    }
}

void TestLyricStyles::cutsNoLetterAtAnySize_data() {
    QTest::addColumn<QString>("style");
    QTest::addColumn<QVariantMap>("values");
    QTest::addColumn<bool>("timed");

    // Hundreds of rows, each of which waits for its words to come to rest:
    // ctest runs them in shares, side by side.
    const int parts = qMax(1, qEnvironmentVariableIntValue("LW_TEST_PARTS"));
    const int part = qEnvironmentVariableIntValue("LW_TEST_PART") % parts;
    int counted = 0;

    for (const QString& style : everyStyle()) {
        for (const BoxSize& size : kBoxSizes) {
            if (counted++ % parts != part) {
                continue;
            }

            const QString row = style + QLatin1Char('/') + QLatin1String(size.name);
            const QVariantMap values{{QStringLiteral("widthFraction"), size.widthFraction},
                                     {QStringLiteral("fontSizePx"), size.fontSizePx},
                                     {QStringLiteral("linesAbove"), size.linesAbove},
                                     {QStringLiteral("linesBelow"), size.linesBelow}};
            QTest::newRow(qPrintable(row)) << style << values << false;
            if (lw::style::lyricStyleFollowsWords(style)) {
                QTest::newRow(qPrintable(row + QLatin1String("/words"))) << style << values << true;
            }
        }
    }
}

namespace {

// How visible an item is once everything it sits in is counted.
[[nodiscard]] qreal shownOpacity(QQuickItem* item, QQuickItem* upTo) {
    qreal opacity = 1.0;
    for (QQuickItem* at = item; at != nullptr && at != upTo; at = at->parentItem()) {
        if (!at->isVisible()) {
            return 0.0;
        }
        opacity *= at->opacity();
    }
    return opacity;
}

// Where a text's letters are, rather than the item round them, which is
// often as wide as the box whatever it holds.
[[nodiscard]] QRectF letters(QQuickItem* text) {
    const qreal width = text->property("contentWidth").toReal();
    const qreal height = text->property("contentHeight").toReal();
    const int horizontal = text->property("effectiveHorizontalAlignment").toInt();
    const int vertical = text->property("verticalAlignment").toInt();

    qreal x = 0;
    if (horizontal & Qt::AlignRight) {
        x = text->width() - width;
    } else if (horizontal & Qt::AlignHCenter) {
        x = (text->width() - width) / 2;
    }
    qreal y = 0;
    if (vertical & Qt::AlignBottom) {
        y = text->height() - height;
    } else if (vertical & Qt::AlignVCenter) {
        y = (text->height() - height) / 2;
    }
    return {x, y, width, height};
}

// What can be seen to be cut: words, and the scraps, tiles and panels
// they are drawn on. Anything as large as the box is a background and is
// meant to fill it.
void collectTexts(QQuickItem* item, QList<QQuickItem*>& found) {
    if (item == nullptr) {
        return;
    }
    if (item->inherits("QQuickText")) {
        found.append(item);
    } else if (item->inherits("QQuickRectangle")) {
        const QColor fill = item->property("color").value<QColor>();
        if (fill.alpha() > 12 && item->width() > 2 && item->height() > 2) {
            found.append(item);
        }
    }
    for (QQuickItem* child : item->childItems()) {
        collectTexts(child, found);
    }
}

}  // namespace

void TestLyricStyles::cutsNoLetterAtAnySize() {
    QFETCH(QString, style);
    QFETCH(QVariantMap, values);
    QFETCH(bool, timed);

    show(style, true, values, songFor(style, awkwardSong(), timed));
    if (QTest::currentTestFailed()) {
        return;
    }

    // Whatever moves when a line arrives has finished moving.
    QTest::qWait(1600);
    (void)m_view->grabWindow();

    QQuickItem* const frame = box();
    const QRectF room(0, 0, frame->width(), frame->height());

    QList<QQuickItem*> texts;
    collectTexts(frame, texts);

    QStringList cut;
    for (QQuickItem* text : texts) {
        const bool isText = text->inherits("QQuickText");
        const QString words = isText ? text->property("text").toString().trimmed() : QString{};
        if ((isText && words.isEmpty()) || shownOpacity(text, frame) < 0.05) {
            continue;
        }
        // Only the line being sung has to be whole: the lines either side
        // of it slide out past the edges on purpose in the styles that show
        // them.
        if (isText && !kAwkwardLine.contains(words, Qt::CaseInsensitive)) {
            continue;
        }
        // A text stretched to its ink fits its letters, not the line box
        // round them, to the slot: the box is meant to be larger than that.
        if (isText && text->parentItem() != nullptr && text->parentItem()->property("inkBox").isValid()) {
            continue;
        }
        const QRectF own = isText ? letters(text) : QRectF(0, 0, text->width(), text->height());
        if (!isText && own.width() >= room.width() * 0.98 && own.height() >= room.height() * 0.5) {
            continue;
        }

        // Cut down by anything between it and the box that clips on
        // purpose, as a split-flap tile clips half a letter.
        QRectF drawn = text->mapRectToItem(frame, own);
        for (QQuickItem* at = text->parentItem(); at != nullptr && at != frame; at = at->parentItem()) {
            if (at->clip()) {
                // A style's own frame clips at the box too, which is the
                // very cut being looked for: only something smaller counts.
                const QRectF clipped = at->mapRectToItem(frame, QRectF(0, 0, at->width(), at->height()));
                if (!clipped.adjusted(-1.5, -1.5, 1.5, 1.5).contains(room)) {
                    drawn = drawn.intersected(clipped);
                }
            }
        }
        if (drawn.isEmpty()) {
            continue;
        }

        // Grace for rounding and for a shadow a couple of pixels off the
        // words, which nobody sees cut.
        if (!room.adjusted(-3, -3, 3, 3).contains(drawn)) {
            cut.append(QStringLiteral("'%1' at %2,%3 %4x%5 in %6x%7")
                           .arg(isText ? text->property("text").toString().left(24)
                                       : QStringLiteral("[%1 %2]").arg(QString::fromUtf8(text->metaObject()->className()).left(14),
                                                                       text->objectName()))
                           .arg(drawn.x(), 0, 'f', 0)
                           .arg(drawn.y(), 0, 'f', 0)
                           .arg(drawn.width(), 0, 'f', 0)
                           .arg(drawn.height(), 0, 'f', 0)
                           .arg(room.width(), 0, 'f', 0)
                           .arg(room.height(), 0, 'f', 0));
        }
    }

    QVERIFY2(cut.isEmpty(), qPrintable(cut.join(QStringLiteral("; "))));
}

QTEST_MAIN(TestLyricStyles)
#include "tst_lyric_styles.moc"
