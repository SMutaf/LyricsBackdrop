#include "core/enums.h"
#include "core/i_rhythm_source.h"
#include "core/lyrics_document.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/particle_ring.h"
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

// Music, as the view's scene is handed it: a beat, and something in each of
// the three parts of the sound, which is all a ring reads.
class Speakers final : public lw::core::IRhythmSource {
public:
    void play() {
        lw::core::RhythmFrame frame;
        frame.beatStrength = 0.9;
        frame.bass = 0.8;
        frame.mid = 0.6;
        frame.treble = 0.5;

        setFrame(frame);
        setActive(true);
    }
};

// By the exact kind rather than by a name that contains it: the quiet ring
// and the particle ring are both called something ending in RingItem, and
// looking for one of them would otherwise find the other.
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

// The scene is built twice, once for what goes behind the words and once for
// what goes in front, and only one of the two is shown. What is on screen is
// the shown one, so that is the one to measure.
[[nodiscard]] QQuickItem* shown(const QList<QQuickItem*>& found) {
    for (QQuickItem* item : found) {
        if (item->isVisible()) {
            return item;
        }
    }

    return found.isEmpty() ? nullptr : found.first();
}

}  // namespace

// The ring of smoke, drawn.
//
// These run on the software renderer, which cannot run a shader of ours, so
// what they mostly watch is the half of this that has to work there: that
// the quiet ring is what is shown, that it is the one that is shown, and
// that the particles are not drawn at all rather than drawn badly.
class TestRingView : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void standsWhereTheSceneAsksFor();
    void handsOverTheParticlesTheQualityMeans_data();
    void handsOverTheParticlesTheQualityMeans();
    void showsOneRingAndOnlyOne();
    void drawsTheQuietRingWhereNothingCanRunAShader();
    void movesWhileSomethingIsPlaying();
    void breathesWhenNothingIsPlaying();
    void takesTheColourItWasGiven();
    void runsTheColourRoundTheRingWhenAskedForAGradient();

private:
    void show(const StyleDocument& document);
    [[nodiscard]] QQuickItem* smoke() const;
    [[nodiscard]] QQuickItem* quiet() const;
    [[nodiscard]] QQuickItem* composition() const;

    std::unique_ptr<lw::state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<lw::state::InProcessStateSource> m_source;
    std::unique_ptr<lw::view::LyricsViewModel> m_model;
    std::unique_ptr<Speakers> m_speakers;
    std::unique_ptr<QQuickView> m_view;
};

void TestRingView::initTestCase() {
    lw::view::registerQmlTypes();
}

void TestRingView::init() {
    m_publisher = std::make_unique<lw::state::LyricsStatePublisher>();
    m_source = std::make_unique<lw::state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<lw::view::LyricsViewModel>(*m_source);
    m_speakers = std::make_unique<Speakers>();

    m_model->setRhythmSource(m_speakers.get());

    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
    m_publisher->setLyrics(lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First line of the placeholder song")}}));
}

void TestRingView::cleanup() {
    m_view.reset();
    m_model.reset();
    m_speakers.reset();
    m_source.reset();
    m_publisher.reset();
}

void TestRingView::show(const StyleDocument& document) {
    m_publisher->setStyle(document.toJson());

    m_view = std::make_unique<QQuickView>();
    m_view->setInitialProperties(
        {{QStringLiteral("lyrics"), QVariant::fromValue(static_cast<QObject*>(m_model.get()))}});
    m_view->setResizeMode(QQuickView::SizeRootObjectToView);
    // Dark behind it, as a desktop would be: the window's own colour is
    // white, which a white ring cannot be told apart from.
    m_view->setColor(Qt::black);
    m_view->resize(kViewWidth, kViewHeight);
    m_view->setSource(QUrl(QStringLiteral("qrc:/lw/view/LyricsView.qml")));

    QVERIFY2(
        m_view->status() != QQuickView::Error,
        qPrintable(m_view->errors().isEmpty() ? QString{} : m_view->errors().first().toString()));

    m_view->show();

    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());
}

// Both rings are looked for inside the composition that is shown, so that
// the pair being measured is the pair on screen.
QQuickItem* TestRingView::smoke() const {
    QList<QQuickItem*> found;
    collect(composition(), QStringLiteral("::RingItem"), found);

    return found.isEmpty() ? nullptr : found.first();
}

QQuickItem* TestRingView::quiet() const {
    QList<QQuickItem*> found;
    collect(composition(), QStringLiteral("::QuietRingItem"), found);

    return found.isEmpty() ? nullptr : found.first();
}

QQuickItem* TestRingView::composition() const {
    QList<QQuickItem*> found;
    collectNamed(
        m_view == nullptr ? nullptr : m_view->rootObject(), QStringLiteral("particleRing"), found);

    return shown(found);
}

void TestRingView::standsWhereTheSceneAsksFor() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kParticlesType));
    QVERIFY(document.setValue(id, QStringLiteral("x"), 0.25));
    QVERIFY(document.setValue(id, QStringLiteral("y"), 0.6));

    show(document);

    QQuickItem* whole = composition();
    QVERIFY(whole != nullptr);

    // On the middle it was given, and square: a ring measured across the
    // width would be an ellipse on a wide screen.
    const QPointF at = whole->mapToItem(nullptr, QPointF(0, 0));

    QCOMPARE(at.x() + whole->width() / 2, kViewWidth * 0.25);
    QCOMPARE(at.y() + whole->height() / 2, kViewHeight * 0.6);
    QCOMPARE(whole->width(), whole->height());

    // And big enough to hold the smoke as well as the ring, so nothing is
    // cut off at the edge when a beat opens it out.
    const qreal radius = document.value(id, QStringLiteral("radius")).toReal();
    QVERIFY2(whole->width() > radius * 2.0 * kViewHeight,
             qPrintable(QString::number(whole->width())));
}

void TestRingView::handsOverTheParticlesTheQualityMeans_data() {
    QTest::addColumn<QString>("quality");
    QTest::addColumn<int>("particles");

    QTest::newRow("low") << QStringLiteral("low") << 4000;
    QTest::newRow("medium") << QStringLiteral("medium") << 12000;
    QTest::newRow("high") << QStringLiteral("high") << 40000;
}

void TestRingView::handsOverTheParticlesTheQualityMeans() {
    QFETCH(QString, quality);
    QFETCH(int, particles);

    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kParticlesType));
    QVERIFY(document.setValue(id, QStringLiteral("quality"), quality) ||
            quality == QStringLiteral("medium"));

    show(document);

    QQuickItem* item = smoke();
    QVERIFY(item != nullptr);

    // The view is told a number, not a word: what a quality means is the
    // engine's business.
    QTRY_COMPARE_WITH_TIMEOUT(item->property("count").toInt(), particles, 3000);
}

void TestRingView::showsOneRingAndOnlyOne() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kParticlesType)).isEmpty());

    show(document);

    QVERIFY(smoke() != nullptr);
    QVERIFY(quiet() != nullptr);

    // Both are built, and exactly one of them is shown. Two rings at once
    // would be worse than either.
    QVERIFY2(smoke()->isVisible() != quiet()->isVisible(),
             smoke()->isVisible() ? "both are shown" : "neither is shown");
}

void TestRingView::drawsTheQuietRingWhereNothingCanRunAShader() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kParticlesType)).isEmpty());

    show(document);

    QQuickItem* particles = smoke();
    QVERIFY(particles != nullptr);

    // Which way round it is follows from the renderer rather than from
    // anything the document says.
    const bool able = lw::view::rendererRunsOurShaders(particles);
    QCOMPARE(particles->property("drawable").toBool(), able);

    QVERIFY(quiet() != nullptr);
    QCOMPARE(quiet()->isVisible(), !able);
    QCOMPARE(particles->isVisible(), able);

    if (able) {
        QSKIP("this renderer runs the particles, so there is no fallback to look at");
    }

    // And the fallback is a ring somebody can see: a theme that drew
    // nothing on a machine without a graphics device would be a theme that
    // looks broken there.
    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());

    QQuickItem* whole = composition();
    QVERIFY(whole != nullptr);

    const QPointF at = whole->mapToItem(nullptr, QPointF(0, 0));
    const QColor background = drawn.pixelColor(2, 2);

    int lit = 0;
    for (int y = static_cast<int>(at.y()); y < at.y() + whole->height(); y += 2) {
        for (int x = static_cast<int>(at.x()); x < at.x() + whole->width(); x += 2) {
            if (x >= 0 && y >= 0 && x < drawn.width() && y < drawn.height() &&
                drawn.pixelColor(x, y) != background) {
                ++lit;
            }
        }
    }

    QVERIFY2(lit > 200, qPrintable(QString::number(lit)));
}

void TestRingView::movesWhileSomethingIsPlaying() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kParticlesType)).isEmpty());

    show(document);
    m_speakers->play();

    QQuickItem* item = smoke();
    QVERIFY(item != nullptr);

    // The beat reaches it, and the smoke keeps travelling: both arrive from
    // the model frame by frame, so this is a matter of waiting rather than
    // of telling it to move.
    QTRY_VERIFY_WITH_TIMEOUT(item->property("swell").toReal() > 0.2, 3000);

    const qreal travelled = item->property("drift").toReal();
    QTRY_VERIFY_WITH_TIMEOUT(item->property("drift").toReal() > travelled, 3000);
}

void TestRingView::breathesWhenNothingIsPlaying() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kParticlesType)).isEmpty());

    show(document);

    // Nothing is listening, and the ring still breathes: stopped with the
    // song, it froze mid-breath, which looked broken rather than quiet.
    QVERIFY(m_model->style()->isMoving());
    QTest::qWait(1500);
    QVERIFY(m_model->style()->isMoving());
}

void TestRingView::takesTheColourItWasGiven() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kParticlesType));
    QVERIFY(document.setValue(id, QStringLiteral("colorMode"), QStringLiteral("single")));
    QVERIFY(document.setValue(id, QStringLiteral("color"), QStringLiteral("#ff8844")));

    show(document);

    QVERIFY(smoke() != nullptr);
    QVERIFY(quiet() != nullptr);

    // Whichever of the two is drawn, it is drawn in the colour that was
    // asked for.
    QCOMPARE(smoke()->property("color").value<QColor>().rgb(),
             QColor(QStringLiteral("#ff8844")).rgb());
    QCOMPARE(quiet()->property("color").value<QColor>().rgb(),
             QColor(QStringLiteral("#ff8844")).rgb());
}

void TestRingView::runsTheColourRoundTheRingWhenAskedForAGradient() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kParticlesType));
    QVERIFY(document.setValue(id, QStringLiteral("colorMode"), QStringLiteral("gradient")));
    QVERIFY(document.setValue(id, QStringLiteral("color"), QStringLiteral("#66ccff")));
    QVERIFY(document.setValue(id, QStringLiteral("colorTo"), QStringLiteral("#ffcc66")));

    show(document);

    QVERIFY(smoke() != nullptr);
    QVERIFY(smoke()->property("gradient").toBool());
    QCOMPARE(smoke()->property("colorTo").value<QColor>().rgb(),
             QColor(QStringLiteral("#ffcc66")).rgb());

    // And white is not a gradient, whatever the second colour says.
    StyleDocument plain = StyleDocument::defaults();
    QVERIFY(!plain.addElement(QString::fromUtf8(lw::style::kParticlesType)).isEmpty());

    m_view.reset();
    show(plain);

    QVERIFY(smoke() != nullptr);
    QVERIFY(!smoke()->property("gradient").toBool());
}

QTEST_MAIN(TestRingView)
#include "tst_ring_view.moc"
