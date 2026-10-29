#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/track_info.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

#include <QColor>
#include <QDir>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QQuickItem>
#include <QQuickView>
#include <QString>
#include <QTest>
#include <QUrl>
#include <QVariant>

#include <cmath>
#include <memory>

using lw::style::StyleDocument;

namespace {

constexpr int kViewWidth = 1280;
constexpr int kViewHeight = 720;

const QString kLyrics = QStringLiteral("lyrics");

// Down the drawn tree rather than the object tree: a delegate's parent is
// the item it is drawn in, which is not always the object that owns it.
void collect(QQuickItem* item, const QString& type, QList<QQuickItem*>& found) {
    if (item == nullptr) {
        return;
    }

    if (QString::fromUtf8(item->metaObject()->className()).contains(type)) {
        found.append(item);
    }

    for (QQuickItem* child : item->childItems()) {
        collect(child, type, found);
    }
}

}  // namespace

// The record, drawn.
//
// What matters here is not how it looks but that it is there, that it is the
// size the document asked for, and that it turns while something is playing
// and comes to a stop when nothing is.
class TestRecordView : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void drawsARecordTheSizeTheDocumentAsks();
    void turnsWhileSomethingIsPlaying();
    void comesToAStopWhenNothingIs();
    void drawsNoRecordWhenTheSceneHasNone();
    void putsTheAlbumArtOnTheLabel();
    void putsTheWordsUnderTheRecord();
    void movesTheWordsWithTheRecord();
    void leavesTheWordsWhereTheyWereWhenUnlinked();
    void showsTheSongsNameBetweenThem();
    void leavesThePaperLabelWhenThereIsNoArt();

private:
    void show(const StyleDocument& document, bool playing);
    [[nodiscard]] QQuickItem* record() const;
    [[nodiscard]] QColor labelColour();
    [[nodiscard]] QQuickItem* box() const;
    [[nodiscard]] QQuickItem* trackLine() const;
    [[nodiscard]] QString someArtwork();

    std::unique_ptr<lw::state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<lw::state::InProcessStateSource> m_source;
    std::unique_ptr<lw::view::LyricsViewModel> m_model;
    std::unique_ptr<QQuickView> m_view;
};

void TestRecordView::initTestCase() {
    lw::view::registerQmlTypes();
}

void TestRecordView::init() {
    m_publisher = std::make_unique<lw::state::LyricsStatePublisher>();
    m_source = std::make_unique<lw::state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<lw::view::LyricsViewModel>(*m_source);
}

void TestRecordView::cleanup() {
    m_view.reset();
    m_model.reset();
    m_source.reset();
    m_publisher.reset();
}

void TestRecordView::show(const StyleDocument& document, bool playing) {
    m_publisher->setLyrics(lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First line of the placeholder song")},
         {4000, QStringLiteral("Second line, a little longer than the one before it")}}));

    m_publisher->setPlaybackState(playing ? lw::core::PlaybackState::Playing
                                          : lw::core::PlaybackState::Paused);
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

    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());
}

QQuickItem* TestRecordView::record() const {
    QList<QQuickItem*> found;
    collect(
        m_view == nullptr ? nullptr : m_view->rootObject(), QStringLiteral("RecordItem"), found);

    return found.isEmpty() ? nullptr : found.first();
}

void TestRecordView::drawsARecordTheSizeTheDocumentAsks() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kRecordType));
    QVERIFY(document.setValue(id, QStringLiteral("size"), 0.5));

    show(document, true);

    QQuickItem* disc = record();
    QVERIFY(disc != nullptr);

    // Half the screen's height, and round: a record measured across the
    // width would be an ellipse on a wide screen.
    QCOMPARE(disc->height(), kViewHeight * 0.5);
    QCOMPARE(disc->width(), disc->height());
}

void TestRecordView::turnsWhileSomethingIsPlaying() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kRecordType)).isEmpty());

    show(document, true);

    QQuickItem* disc = record();
    QVERIFY(disc != nullptr);

    const qreal before = disc->rotation();

    // Drawn frame by frame by the view's own clock, so this is a matter of
    // waiting rather than of telling it to move.
    QTRY_VERIFY_WITH_TIMEOUT(disc->rotation() != before, 3000);
}

void TestRecordView::comesToAStopWhenNothingIs() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kRecordType)).isEmpty());

    show(document, false);

    QQuickItem* disc = record();
    QVERIFY(disc != nullptr);

    // Nothing is playing, so after a moment nothing is moving either and
    // the scene has stopped being drawn.
    QTRY_VERIFY_WITH_TIMEOUT(!m_model->style()->isMoving(), 4000);

    const qreal stoppedAt = disc->rotation();
    QTest::qWait(300);
    QCOMPARE(disc->rotation(), stoppedAt);
}

// A picture of its own making, so that nothing here is anybody's cover.
QString TestRecordView::someArtwork() {
    const QString where = QDir(QDir::tempPath()).filePath(QStringLiteral("lw-test-artwork.png"));

    QImage made(64, 64, QImage::Format_RGB32);
    made.fill(QColor(0x30, 0x70, 0xb0));

    return made.save(where) ? where : QString{};
}

// The colour in the middle of the label, which is what says whether the
// album art reached it.
QColor TestRecordView::labelColour() {
    const QImage drawn = m_view->grabWindow();
    if (drawn.isNull()) {
        return {};
    }

    QQuickItem* disc = record();
    if (disc == nullptr) {
        return {};
    }

    const QPointF middle = disc->mapToScene(QPointF(disc->width() / 2, disc->height() / 2));
    return drawn.pixelColor(static_cast<int>(middle.x()),
                            static_cast<int>(middle.y() - disc->height() * 0.12));
}

void TestRecordView::putsTheAlbumArtOnTheLabel() {
    const QString artwork = someArtwork();
    QVERIFY(!artwork.isEmpty());

    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kRecordType)).isEmpty());

    m_publisher->setArtworkPath(artwork);
    show(document, true);

    QQuickItem* disc = record();
    QVERIFY(disc != nullptr);
    QCOMPARE(disc->property("artwork").toUrl(), QUrl::fromLocalFile(artwork));

    // The picture itself, on the label: it is painted into the record, so
    // it turns with it and needs no shader to be cut to a circle.
    QColor shown;
    QTRY_VERIFY_WITH_TIMEOUT((shown = labelColour()).blue() > shown.red() + 40, 3000);
    QVERIFY2(shown.blue() > 120, qPrintable(shown.name()));
}

void TestRecordView::leavesThePaperLabelWhenThereIsNoArt() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kRecordType)).isEmpty());

    show(document, true);

    // Nothing was published, so there is nothing to put on the label and
    // the paper the record was painted with is what shows.
    QVERIFY(record() != nullptr);
    QVERIFY(record()->property("artwork").toUrl().isEmpty());

    const QColor paper = labelColour();
    QVERIFY2(paper.red() > paper.blue(), qPrintable(paper.name()));
}

QQuickItem* TestRecordView::box() const {
    QQuickItem* root = m_view == nullptr ? nullptr : m_view->rootObject();
    return root == nullptr ? nullptr : root->findChild<QQuickItem*>(QStringLiteral("lyricsBox"));
}

QQuickItem* TestRecordView::trackLine() const {
    QQuickItem* root = m_view == nullptr ? nullptr : m_view->rootObject();
    return root == nullptr ? nullptr : root->findChild<QQuickItem*>(QStringLiteral("trackLine"));
}

void TestRecordView::putsTheWordsUnderTheRecord() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kRecordType));
    QVERIFY(document.setValue(id, QStringLiteral("y"), 0.25));
    QVERIFY(document.setValue(id, QStringLiteral("size"), 0.3));

    // A box small enough to fit under it: the screen is the one edge the
    // words cannot be pushed past, and a tall box under a large record
    // would be held back by it.
    QVERIFY(document.setValue(QStringLiteral("lyrics"), QStringLiteral("linesAbove"), 0));
    QVERIFY(document.setValue(QStringLiteral("lyrics"), QStringLiteral("linesBelow"), 1));

    show(document, true);

    QQuickItem* disc = record();
    QVERIFY(disc != nullptr);
    QVERIFY(box() != nullptr);

    // Measured where they are drawn rather than inside their parents: a
    // record sits in an item of its own.
    const QPointF discAt = disc->mapToItem(nullptr, QPointF(0, 0));
    const QPointF boxAt = box()->mapToItem(nullptr, QPointF(0, 0));

    // Under it, not over it and not beside it.
    const qreal bottom = discAt.y() + disc->height();
    QVERIFY2(boxAt.y() >= bottom, qPrintable(QString::number(boxAt.y())));

    // And on the same middle, so the two read as one thing.
    const qreal recordMiddle = discAt.x() + disc->width() / 2;
    const qreal wordsMiddle = boxAt.x() + box()->width() / 2;
    QVERIFY2(std::abs(recordMiddle - wordsMiddle) < 1.0,
             qPrintable(QString::number(wordsMiddle - recordMiddle)));
}

void TestRecordView::movesTheWordsWithTheRecord() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kRecordType));
    QVERIFY(document.setValue(id, QStringLiteral("x"), 0.3));
    QVERIFY(document.setValue(id, QStringLiteral("y"), 0.3));

    show(document, true);
    QVERIFY(box() != nullptr);

    const qreal before = box()->x();

    // Dragged across the screen, which is what the preview does to it.
    QVERIFY(document.setValue(id, QStringLiteral("x"), 0.7));
    m_publisher->setStyle(document.toJson());

    QTRY_VERIFY(box()->x() > before + 100);
}

void TestRecordView::leavesTheWordsWhereTheyWereWhenUnlinked() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kRecordType));
    QVERIFY(document.setValue(id, QStringLiteral("y"), 0.3));
    QVERIFY(document.setValue(QStringLiteral("lyrics"), QStringLiteral("followsRecord"), false));

    show(document, true);

    QQuickItem* root = m_view->rootObject();
    QVERIFY(root != nullptr);
    QVERIFY(box() != nullptr);

    // Unlinked, the words are back where the anchor and the nudge put
    // them, which for the default look is the middle of the screen.
    QVERIFY2(std::abs(box()->y() + box()->height() / 2 - root->height() / 2) < 2.0,
             qPrintable(QString::number(box()->y())));
}

void TestRecordView::showsTheSongsNameBetweenThem() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kRecordType));
    QVERIFY(document.setValue(id, QStringLiteral("y"), 0.25));
    QVERIFY(document.setValue(id, QStringLiteral("size"), 0.3));
    QVERIFY(document.setValue(QStringLiteral("lyrics"), QStringLiteral("showTrackLine"), true));
    QVERIFY(document.setValue(QStringLiteral("lyrics"), QStringLiteral("linesAbove"), 0));
    QVERIFY(document.setValue(QStringLiteral("lyrics"), QStringLiteral("linesBelow"), 1));

    lw::core::TrackInfo track;
    track.title = QStringLiteral("Placeholder Song");
    track.artist = QStringLiteral("Placeholder Artist");
    m_publisher->setTrack(track);

    show(document, true);

    QQuickItem* line = trackLine();
    QVERIFY(line != nullptr);
    QVERIFY(line->isVisible());

    const QString shown = line->property("text").toString();
    QVERIFY2(shown.contains(track.title) && shown.contains(track.artist), qPrintable(shown));

    // Between the record and the words, which is the only place for it.
    QVERIFY(record() != nullptr);
    QVERIFY(box() != nullptr);

    const qreal recordBottom = record()->mapToItem(nullptr, QPointF(0, 0)).y() + record()->height();
    const qreal lineTop = line->mapToItem(nullptr, QPointF(0, 0)).y();
    const qreal boxTop = box()->mapToItem(nullptr, QPointF(0, 0)).y();

    QVERIFY2(lineTop >= recordBottom, qPrintable(QString::number(lineTop)));
    QVERIFY2(lineTop + line->height() <= boxTop + 1.0, qPrintable(QString::number(lineTop)));
}

void TestRecordView::drawsNoRecordWhenTheSceneHasNone() {
    show(StyleDocument::defaults(), true);

    QVERIFY(record() == nullptr);
    QVERIFY(!m_model->style()->isMoving());
}

QTEST_MAIN(TestRecordView)
#include "tst_record_view.moc"
