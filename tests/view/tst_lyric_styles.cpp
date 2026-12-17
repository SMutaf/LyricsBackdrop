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
#include <QQuickItem>
#include <QQuickView>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QUrl>
#include <QVariant>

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

    for (const QString& style : everyStyle()) {
        QTest::newRow(qPrintable(style)) << style;
    }
}

void TestLyricStyles::everyStyleTheSchemaOffersDrawsTheWords() {
    QFETCH(QString, style);

    show(style);

    // Whatever the style does with them, the words of the line being sung
    // are on screen. A style whose file is missing draws nothing at all,
    // which is what this is here to catch.
    const QStringList drawn = drawnText();
    QVERIFY2(!drawn.isEmpty(), qPrintable(style));

    bool sawTheLine = false;
    for (const QString& text : drawn) {
        sawTheLine = sawTheLine || text.contains(QStringLiteral("Second")) ||
                     text.contains(QStringLiteral("longer"));
    }

    QVERIFY2(sawTheLine, qPrintable(style + QLatin1String(": ") + drawn.join(QLatin1Char('|'))));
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

void TestLyricStyles::fallsBackToTheListForLyricsWithNoTiming_data() {
    everyStyleTheSchemaOffersDrawsTheWords_data();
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

    show(style);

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

    for (const QString& style : everyStyle()) {
        for (const BoxSize& size : kBoxSizes) {
            QTest::newRow(qPrintable(style + QLatin1Char('/') + QLatin1String(size.name)))
                << style
                << QVariantMap{{QStringLiteral("widthFraction"), size.widthFraction},
                               {QStringLiteral("fontSizePx"), size.fontSizePx},
                               {QStringLiteral("linesAbove"), size.linesAbove},
                               {QStringLiteral("linesBelow"), size.linesBelow}};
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

    show(style, true, values, awkwardSong());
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
