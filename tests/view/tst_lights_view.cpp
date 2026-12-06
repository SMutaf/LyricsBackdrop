#include "core/enums.h"
#include "core/i_rhythm_source.h"
#include "core/lyrics_document.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/concert_lights.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"
#include "view/renderer_support.h"

#include <QColor>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QQuickItem>
#include <QQuickView>
#include <QRectF>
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

// Music, as the view's scene is handed it.
class Speakers final : public lw::core::IRhythmSource {
public:
    void play() {
        lw::core::RhythmFrame frame;
        frame.beatStrength = 0.9;
        frame.bass = 0.8;
        frame.mid = 0.6;
        frame.treble = 0.5;
        frame.music.intensity = 0.6;
        frame.music.silent = false;

        setFrame(frame);
        setActive(true);
    }
};

void collect(QQuickItem* item, const QString& type, QList<QQuickItem*>& found) {
    if (item == nullptr) {
        return;
    }

    if (QString::fromUtf8(item->metaObject()->className()).endsWith(type)) {
        found.append(item);
    }

    for (QQuickItem* child : item->childItems()) {
        collect(child, type, found);
    }
}

void collectNamed(QQuickItem* item, const QString& name, QList<QQuickItem*>& found) {
    if (item == nullptr) {
        return;
    }

    if (item->objectName() == name) {
        found.append(item);
    }

    for (QQuickItem* child : item->childItems()) {
        collectNamed(child, name, found);
    }
}

// The scene is built twice, behind the words and in front of them, and only
// one of the two is shown.
[[nodiscard]] QQuickItem* shown(const QList<QQuickItem*>& found) {
    for (QQuickItem* item : found) {
        if (item->isVisible()) {
            return item;
        }
    }

    return found.isEmpty() ? nullptr : found.first();
}

[[nodiscard]] StyleDocument withLights(QString* id = nullptr) {
    StyleDocument document = StyleDocument::defaults();
    const QString added = document.addElement(QString::fromUtf8(lw::style::kLightsType));

    // Behind the words, which is where a theme puts it.
    document.moveElement(added, 1);

    if (id != nullptr) {
        *id = added;
    }

    return document;
}

}  // namespace

// The concert lights, drawn.
//
// These run on the software renderer, which cannot run a shader of ours, so
// what they mostly watch is the half that has to work there: that the quiet
// rig is the one shown, and that the shader's item is not drawn at all. The
// numbers the shader would be handed reach the item either way, so those are
// watched too.
class TestLightsView : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void coversTheWholeScreen();
    void handsOverEveryHead_data();
    void handsOverEveryHead();
    void showsOneRigAndOnlyOne();
    void drawsTheQuietRigWhereNothingCanRunAShader();
    void putsTheSpotOnTheWords();
    void putsNoSpotAnywhereWhenItIsTurnedOff();
    void movesWhileSomethingIsPlaying();
    void standsStillWhenNothingIs();
    void gathersTheHeadsOntoOnePointOnADrop();

private:
    void show(const StyleDocument& document);
    [[nodiscard]] QQuickItem* lights() const;
    [[nodiscard]] QQuickItem* quiet() const;
    [[nodiscard]] QQuickItem* rig() const;

    std::unique_ptr<lw::state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<lw::state::InProcessStateSource> m_source;
    std::unique_ptr<lw::view::LyricsViewModel> m_model;
    std::unique_ptr<Speakers> m_speakers;
    std::unique_ptr<QQuickView> m_view;
};

void TestLightsView::initTestCase() {
    lw::view::registerQmlTypes();
}

void TestLightsView::init() {
    m_publisher = std::make_unique<lw::state::LyricsStatePublisher>();
    m_source = std::make_unique<lw::state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<lw::view::LyricsViewModel>(*m_source);
    m_speakers = std::make_unique<Speakers>();

    m_model->setRhythmSource(m_speakers.get());

    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
    m_publisher->setLyrics(lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First line of the placeholder song")}}));
}

void TestLightsView::cleanup() {
    m_view.reset();
    m_model.reset();
    m_speakers.reset();
    m_source.reset();
    m_publisher.reset();
}

void TestLightsView::show(const StyleDocument& document) {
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

QQuickItem* TestLightsView::lights() const {
    QList<QQuickItem*> found;
    collect(rig(), QStringLiteral("::LightsItem"), found);

    return found.isEmpty() ? nullptr : found.first();
}

QQuickItem* TestLightsView::quiet() const {
    QList<QQuickItem*> found;
    collect(rig(), QStringLiteral("::QuietLightsItem"), found);

    return found.isEmpty() ? nullptr : found.first();
}

QQuickItem* TestLightsView::rig() const {
    QList<QQuickItem*> found;
    collectNamed(
        m_view == nullptr ? nullptr : m_view->rootObject(), QStringLiteral("concertLights"), found);

    return shown(found);
}

void TestLightsView::coversTheWholeScreen() {
    show(withLights());

    QQuickItem* whole = rig();
    QVERIFY(whole != nullptr);
    QVERIFY(whole->isVisible());

    // A rig lights the room, not a box in it.
    const QPointF at = whole->mapToItem(nullptr, QPointF(0, 0));
    QCOMPARE(at, QPointF(0, 0));
    QCOMPARE(whole->width(), qreal(kViewWidth));
    QCOMPARE(whole->height(), qreal(kViewHeight));
}

void TestLightsView::handsOverEveryHead_data() {
    QTest::addColumn<int>("heads");

    QTest::newRow("one") << 1;
    QTest::newRow("four") << 4;
    QTest::newRow("eight") << 8;
}

void TestLightsView::handsOverEveryHead() {
    QFETCH(int, heads);

    QString id;
    StyleDocument document = withLights(&id);
    QVERIFY(document.setValue(id, QStringLiteral("beams"), heads) || heads == 4);

    show(document);

    QQuickItem* item = lights();
    QVERIFY(item != nullptr);

    // Seven numbers a head, before anything has played: a rig nobody has
    // played to is still a rig.
    QTRY_COMPARE_WITH_TIMEOUT(item->property("beams").value<QList<qreal>>().size(),
                              heads * lw::style::ConcertLights::kNumbersPerBeam,
                              3000);

    int counted = -1;
    QVERIFY(QMetaObject::invokeMethod(item, "beamCount", Q_RETURN_ARG(int, counted)));
    QCOMPARE(counted, heads);
}

void TestLightsView::showsOneRigAndOnlyOne() {
    show(withLights());

    QVERIFY(lights() != nullptr);
    QVERIFY(quiet() != nullptr);

    QVERIFY2(lights()->isVisible() != quiet()->isVisible(),
             lights()->isVisible() ? "both are shown" : "neither is shown");
}

void TestLightsView::drawsTheQuietRigWhereNothingCanRunAShader() {
    show(withLights());

    QQuickItem* item = lights();
    QVERIFY(item != nullptr);

    const bool able = lw::view::rendererRunsOurShaders(item);
    QCOMPARE(item->property("drawable").toBool(), able);
    QCOMPARE(quiet()->isVisible(), !able);
    QCOMPARE(item->isVisible(), able);

    if (able) {
        QSKIP("this renderer runs the shader, so there is no fallback to look at");
    }

    // And the fallback lights something: a theme that drew nothing on a
    // machine without a graphics device would look broken there.
    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());

    const QColor corner = drawn.pixelColor(2, 2);
    int lit = 0;
    for (int y = 0; y < drawn.height(); y += 4) {
        for (int x = 0; x < drawn.width(); x += 4) {
            if (drawn.pixelColor(x, y) != corner) {
                ++lit;
            }
        }
    }

    QVERIFY2(lit > 500, qPrintable(QString::number(lit)));
}

void TestLightsView::putsTheSpotOnTheWords() {
    show(withLights());

    QQuickItem* item = lights();
    QVERIFY(item != nullptr);

    // The box the view laid the words out in, which is where the spot goes.
    const QRectF box = item->property("spotBox").toRectF();
    QVERIFY2(box.width() > 0.0 && box.height() > 0.0, "the spot was given no box");

    // The default document puts the words in the middle of the screen.
    QVERIFY2(std::abs(box.center().x() - kViewWidth / 2.0) < kViewWidth * 0.1,
             qPrintable(QString::number(box.center().x())));
    QVERIFY2(std::abs(box.center().y() - kViewHeight / 2.0) < kViewHeight * 0.25,
             qPrintable(QString::number(box.center().y())));
}

void TestLightsView::putsNoSpotAnywhereWhenItIsTurnedOff() {
    QString id;
    StyleDocument document = withLights(&id);
    QVERIFY(document.setValue(id, QStringLiteral("followSpot"), false));

    show(document);

    QQuickItem* item = lights();
    QVERIFY(item != nullptr);
    QVERIFY(item->property("spotBox").toRectF().isEmpty());
    QCOMPARE(item->property("spot").toReal(), 0.0);
}

void TestLightsView::movesWhileSomethingIsPlaying() {
    show(withLights());
    m_speakers->play();

    QQuickItem* item = lights();
    QVERIFY(item != nullptr);

    // The haze drifts and the heads come up: both arrive from the model
    // frame by frame.
    const qreal travelled = item->property("hazeTravelled").toReal();
    QTRY_VERIFY_WITH_TIMEOUT(item->property("hazeTravelled").toReal() > travelled, 3000);

    QTRY_VERIFY_WITH_TIMEOUT(
        [item] {
            const QList<qreal> beams = item->property("beams").value<QList<qreal>>();
            int bright = 0;
            for (qsizetype at = 3; at < beams.size();
                 at += lw::style::ConcertLights::kNumbersPerBeam) {
                bright += beams.at(at) > 0.4 ? 1 : 0;
            }
            return bright >= 4;
        }(),
        3000);
}

void TestLightsView::standsStillWhenNothingIs() {
    show(withLights());

    // Nothing is listening, so after a moment the scene has stopped being
    // drawn: the rig costs nothing while it is at its idle.
    QTRY_VERIFY_WITH_TIMEOUT(!m_model->style()->isMoving(), 4000);
}

void TestLightsView::gathersTheHeadsOntoOnePointOnADrop() {
    show(withLights());

    QQuickItem* item = lights();
    QVERIFY(item != nullptr);

    // Straight from the drop's number, so as not to wait for a drop: what
    // is watched is that the view brings the heads in, which is the half
    // that knows the shape of the screen.
    QTRY_COMPARE_WITH_TIMEOUT(item->property("beams").value<QList<qreal>>().size(),
                              4 * lw::style::ConcertLights::kNumbersPerBeam,
                              3000);

    item->setProperty("gather", 1.0);

    qreal first = 0.0;
    qreal last = 0.0;
    QVERIFY(QMetaObject::invokeMethod(item, "drawnAim", Q_RETURN_ARG(qreal, first), Q_ARG(int, 0)));
    QVERIFY(QMetaObject::invokeMethod(item, "drawnAim", Q_RETURN_ARG(qreal, last), Q_ARG(int, 3)));

    // The leftmost head points right and the rightmost left, at the same
    // point in the middle.
    QVERIFY2(first > 0.1, qPrintable(QString::number(first)));
    QVERIFY2(last < -0.1, qPrintable(QString::number(last)));
    QVERIFY2(std::abs(first + last) < 0.05,
             qPrintable(QStringLiteral("%1 and %2").arg(first).arg(last)));
}

QTEST_MAIN(TestLightsView)
#include "tst_lights_view.moc"
