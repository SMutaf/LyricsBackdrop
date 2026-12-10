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

private:
    void show(const QString& style, bool synced = true);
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

void TestLyricStyles::show(const QString& style, bool synced) {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, kStyleKey, style) || style == QStringLiteral("list"));

    if (synced) {
        m_publisher->setLyrics(placeholderSong());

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

QTEST_MAIN(TestLyricStyles)
#include "tst_lyric_styles.moc"
