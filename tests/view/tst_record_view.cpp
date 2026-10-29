#include "core/enums.h"
#include "core/lyrics_document.h"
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
#include <QQuickItem>
#include <QQuickView>
#include <QString>
#include <QTest>
#include <QUrl>
#include <QVariant>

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
    void leavesThePaperLabelWhenThereIsNoArt();

private:
    void show(const StyleDocument& document, bool playing);
    [[nodiscard]] QQuickItem* record() const;
    [[nodiscard]] QColor labelColour();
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

void TestRecordView::drawsNoRecordWhenTheSceneHasNone() {
    show(StyleDocument::defaults(), true);

    QVERIFY(record() == nullptr);
    QVERIFY(!m_model->style()->isMoving());
}

QTEST_MAIN(TestRecordView)
#include "tst_record_view.moc"
