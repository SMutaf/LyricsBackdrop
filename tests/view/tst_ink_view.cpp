#include "core/enums.h"
#include "core/i_rhythm_source.h"
#include "core/lyrics_document.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/ink_flow.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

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

#include <memory>

using lw::style::StyleDocument;

namespace {

constexpr int kViewWidth = 1280;
constexpr int kViewHeight = 720;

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

// By the exact kind rather than by a name that contains it.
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

// The scene is built twice, once for each side of the words, and only one
// of the two is shown. What is on screen is the shown one.
[[nodiscard]] QQuickItem* shown(const QList<QQuickItem*>& found) {
    for (QQuickItem* item : found) {
        if (item->isVisible()) {
            return item;
        }
    }

    return found.isEmpty() ? nullptr : found.first();
}

}  // namespace

// Ink, drawn.
//
// These run on the software renderer, which cannot keep a float texture and
// so cannot run the simulation at all. What they mostly watch is therefore
// the half that has to work there: that the still sheet is what is shown,
// that it is the only thing shown, and that the simulation draws nothing
// rather than something half right.
class TestInkView : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void coversTheSheetTheSceneAsksFor();
    void handsOverTheFilamentsTheQualityMeans_data();
    void handsOverTheFilamentsTheQualityMeans();
    void showsOneSheetAndOnlyOne();
    void drawsTheStillSheetWhereNothingCanSimulate();
    void carriesWhatTheMusicIsDoing();
    void standsStillWhenNothingIsPlaying();
    void turnsThePaperOverWhenAsked();
    void takesTheColourItWasGiven();

private:
    void show(const StyleDocument& document);
    [[nodiscard]] QQuickItem* flowing() const;
    [[nodiscard]] QQuickItem* still() const;
    [[nodiscard]] QQuickItem* sheet() const;

    std::unique_ptr<lw::state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<lw::state::InProcessStateSource> m_source;
    std::unique_ptr<lw::view::LyricsViewModel> m_model;
    std::unique_ptr<Speakers> m_speakers;
    std::unique_ptr<QQuickView> m_view;
};

void TestInkView::initTestCase() {
    lw::view::registerQmlTypes();
}

void TestInkView::init() {
    m_publisher = std::make_unique<lw::state::LyricsStatePublisher>();
    m_source = std::make_unique<lw::state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<lw::view::LyricsViewModel>(*m_source);
    m_speakers = std::make_unique<Speakers>();

    m_model->setRhythmSource(m_speakers.get());

    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
    m_publisher->setLyrics(lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First line of the placeholder song")}}));
}

void TestInkView::cleanup() {
    m_view.reset();
    m_model.reset();
    m_speakers.reset();
    m_source.reset();
    m_publisher.reset();
}

void TestInkView::show(const StyleDocument& document) {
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

QQuickItem* TestInkView::sheet() const {
    QList<QQuickItem*> found;
    collectNamed(
        m_view == nullptr ? nullptr : m_view->rootObject(), QStringLiteral("inkSheet"), found);

    return shown(found);
}

QQuickItem* TestInkView::flowing() const {
    QList<QQuickItem*> found;
    collect(sheet(), QStringLiteral("::InkItem"), found);

    return found.isEmpty() ? nullptr : found.first();
}

QQuickItem* TestInkView::still() const {
    QList<QQuickItem*> found;
    collect(sheet(), QStringLiteral("::QuietInkItem"), found);

    return found.isEmpty() ? nullptr : found.first();
}

void TestInkView::coversTheSheetTheSceneAsksFor() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kInkType));
    QVERIFY(document.setValue(id, QStringLiteral("width"), 0.5));
    QVERIFY(document.setValue(id, QStringLiteral("height"), 0.4));
    QVERIFY(document.setValue(id, QStringLiteral("x"), 0.25));

    show(document);

    QQuickItem* whole = sheet();
    QVERIFY(whole != nullptr);

    QCOMPARE(whole->width(), kViewWidth * 0.5);
    QCOMPARE(whole->height(), kViewHeight * 0.4);

    const QPointF at = whole->mapToItem(nullptr, QPointF(0, 0));
    QCOMPARE(at.x() + whole->width() / 2, kViewWidth * 0.25);
}

void TestInkView::handsOverTheFilamentsTheQualityMeans_data() {
    QTest::addColumn<QString>("quality");
    QTest::addColumn<int>("filaments");

    QTest::newRow("low") << QStringLiteral("low") << 256;
    QTest::newRow("medium") << QStringLiteral("medium") << 1024;
    QTest::newRow("high") << QStringLiteral("high") << 4096;
}

void TestInkView::handsOverTheFilamentsTheQualityMeans() {
    QFETCH(QString, quality);
    QFETCH(int, filaments);

    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kInkType));
    // Setting a value to what it already is is refused, and the preset's
    // own quality is one of the three being asked for here.
    const QString already = document.resolved(id).value(QStringLiteral("quality")).toString();
    QVERIFY(document.setValue(id, QStringLiteral("quality"), quality) || quality == already);

    show(document);

    QQuickItem* item = flowing();
    QVERIFY(item != nullptr);

    // The view is told a number, not a word: what a quality means is the
    // engine's business.
    QTRY_COMPARE_WITH_TIMEOUT(item->property("count").toInt(), filaments, 3000);
}

void TestInkView::showsOneSheetAndOnlyOne() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kInkType)).isEmpty());

    show(document);

    QVERIFY(flowing() != nullptr);
    QVERIFY(still() != nullptr);

    QVERIFY2(flowing()->isVisible() != still()->isVisible(),
             flowing()->isVisible() ? "both are shown" : "neither is shown");
}

void TestInkView::drawsTheStillSheetWhereNothingCanSimulate() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kInkType)).isEmpty());

    show(document);

    QQuickItem* simulated = flowing();
    QVERIFY(simulated != nullptr);

    const bool able = simulated->property("drawable").toBool();

    QVERIFY(still() != nullptr);
    QCOMPARE(still()->isVisible(), !able);
    QCOMPARE(simulated->isVisible(), able);

    if (able) {
        QSKIP("this device can keep a float texture, so there is no fallback to look at");
    }

    // And the fallback is ink somebody can see. There is no panel behind
    // it any more, so what is looked for is the strands themselves
    // standing out from whatever was already there.
    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());

    QQuickItem* whole = sheet();
    QVERIFY(whole != nullptr);

    const QPointF at = whole->mapToItem(nullptr, QPointF(0, 0));
    const QColor background = drawn.pixelColor(2, 2);

    int lit = 0;
    for (int y = static_cast<int>(at.y()); y < at.y() + whole->height(); y += 2) {
        for (int x = static_cast<int>(at.x()); x < at.x() + whole->width(); x += 2) {
            if (x < 0 || y < 0 || x >= drawn.width() || y >= drawn.height()) {
                continue;
            }

            if (drawn.pixelColor(x, y) != background) {
                ++lit;
            }
        }
    }

    QVERIFY2(lit > 200, qPrintable(QString::number(lit)));
}

void TestInkView::carriesWhatTheMusicIsDoing() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kInkType)).isEmpty());

    show(document);
    m_speakers->play();

    QQuickItem* item = flowing();
    QVERIFY(item != nullptr);

    // The beat reaches it and the flow keeps travelling, whether or not
    // this machine can draw with either.
    QTRY_VERIFY_WITH_TIMEOUT(item->property("burst").toReal() > 0.2, 3000);

    const qreal travelled = item->property("travelled").toReal();
    QTRY_VERIFY_WITH_TIMEOUT(item->property("travelled").toReal() > travelled, 3000);
}

void TestInkView::standsStillWhenNothingIsPlaying() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kInkType)).isEmpty());

    show(document);

    // Nothing is listening, so after a moment the scene has stopped being
    // drawn and the ink is left where it lies.
    QTRY_VERIFY_WITH_TIMEOUT(!m_model->style()->isMoving(), 5000);
}

void TestInkView::turnsThePaperOverWhenAsked() {
    StyleDocument light = StyleDocument::defaults();
    QVERIFY(!light.addElement(QString::fromUtf8(lw::style::kInkType)).isEmpty());

    // Ink starts by taking its colour from the wallpaper, which means it is
    // drawn as an amount of ink and laid over, not added.
    show(light);
    QVERIFY(flowing() != nullptr);
    QVERIFY(!flowing()->property("added").toBool());

    // Light strands are added to whatever is behind them, so nothing is
    // ever darkened and there is no panel to darken it with.
    StyleDocument added = StyleDocument::defaults();
    const QString addedId = added.addElement(QString::fromUtf8(lw::style::kInkType));
    QVERIFY(added.setValue(addedId, QStringLiteral("paperMode"), QStringLiteral("light")));

    m_view.reset();
    show(added);

    QVERIFY(flowing() != nullptr);
    QVERIFY(flowing()->property("added").toBool());

    StyleDocument dark = StyleDocument::defaults();
    const QString id = dark.addElement(QString::fromUtf8(lw::style::kInkType));
    QVERIFY(dark.setValue(id, QStringLiteral("paperMode"), QStringLiteral("dark")));

    m_view.reset();
    show(dark);

    QVERIFY(flowing() != nullptr);
    QVERIFY(!flowing()->property("added").toBool());
}

void TestInkView::takesTheColourItWasGiven() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kInkType));
    // One colour of its own is what ink starts as, so only the colour
    // itself has to be said here.
    QCOMPARE(document.resolved(id).value(QStringLiteral("colorMode")).toString(),
             QStringLiteral("single"));
    QVERIFY(document.setValue(id, QStringLiteral("color"), QStringLiteral("#2a1d5e")));

    // On a ground of its own choosing. Taking its colour from the
    // wallpaper, which is what ink starts as, it has no colour of its own.
    QVERIFY(document.setValue(id, QStringLiteral("paperMode"), QStringLiteral("dark")));

    show(document);

    QVERIFY(flowing() != nullptr);
    QVERIFY(still() != nullptr);

    // Whichever of the two is drawn, it is drawn in the colour asked for.
    QCOMPARE(flowing()->property("color").value<QColor>().rgb(),
             QColor(QStringLiteral("#2a1d5e")).rgb());
    QCOMPARE(still()->property("color").value<QColor>().rgb(),
             QColor(QStringLiteral("#2a1d5e")).rgb());
}

QTEST_MAIN(TestInkView)
#include "tst_ink_view.moc"
