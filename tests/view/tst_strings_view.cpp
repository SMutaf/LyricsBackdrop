#include "core/enums.h"
#include "core/i_rhythm_source.h"
#include "core/lyrics_document.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "style/wave_strings.h"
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

#include <algorithm>
#include <cmath>
#include <memory>

using lw::style::StyleDocument;

namespace {

constexpr int kViewWidth = 1280;
constexpr int kViewHeight = 720;

// Music, as the view's scene is handed it: a spectrum with something in the
// middle of it, which is what the strings listen to by default.
class Speakers final : public lw::core::IRhythmSource {
public:
    void play() {
        lw::core::RhythmFrame frame;
        frame.bass = 0.5;
        frame.mid = 0.9;
        frame.treble = 0.4;
        frame.binLowHz = 30.0;
        frame.binHighHz = 16000.0;

        for (int bin = 0; bin < 32; ++bin) {
            frame.bins.append(0.9);
        }

        setFrame(frame);
        setActive(true);
    }
};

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

// The strings, drawn: one wave several times over, and what each mode does
// to it.
class TestStringsView : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void drawsTheStringsTheSceneAsksFor();
    void handsOverOneWaveForAllOfThem();
    void drawsEveryModeTheSchemaOffers_data();
    void drawsEveryModeTheSchemaOffers();
    void standsStillWhenNothingIsPlaying();
    void givesEveryStringAColourInEveryMode_data();
    void givesEveryStringAColourInEveryMode();
    void paintsThemWhiteUntilSomebodySaysOtherwise();
    void takesTheOneColourItWasGiven();
    void givesEachStringItsOwnColourFromThePalette();
    void runsTheColourAlongTheStringWhenAskedForAGradient();
    void spreadsTheColoursWhenEachStringHasItsOwn();
    void turnsTheColoursOverTimeWhenAskedTo();
    void keepsTheSwingInsideTheHeightItWasGiven();

private:
    void show(const StyleDocument& document);
    [[nodiscard]] QQuickItem* strings() const;
    [[nodiscard]] QVariantList carried() const;
    [[nodiscard]] QList<QColor> colours() const;

    std::unique_ptr<lw::state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<lw::state::InProcessStateSource> m_source;
    std::unique_ptr<lw::view::LyricsViewModel> m_model;
    std::unique_ptr<Speakers> m_speakers;
    std::unique_ptr<QQuickView> m_view;
};

void TestStringsView::initTestCase() {
    lw::view::registerQmlTypes();
}

void TestStringsView::init() {
    m_publisher = std::make_unique<lw::state::LyricsStatePublisher>();
    m_source = std::make_unique<lw::state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<lw::view::LyricsViewModel>(*m_source);
    m_speakers = std::make_unique<Speakers>();

    m_model->setRhythmSource(m_speakers.get());

    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
    m_publisher->setLyrics(lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First line of the placeholder song")}}));
}

void TestStringsView::cleanup() {
    m_view.reset();
    m_model.reset();
    m_speakers.reset();
    m_source.reset();
    m_publisher.reset();
}

void TestStringsView::show(const StyleDocument& document) {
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

QQuickItem* TestStringsView::strings() const {
    QList<QQuickItem*> found;
    collect(
        m_view == nullptr ? nullptr : m_view->rootObject(), QStringLiteral("StringsItem"), found);

    return found.isEmpty() ? nullptr : found.first();
}

QVariantList TestStringsView::carried() const {
    return strings() == nullptr ? QVariantList{} : strings()->property("strings").toList();
}

QList<QColor> TestStringsView::colours() const {
    QList<QColor> found;
    if (strings() == nullptr) {
        return found;
    }

    const QVariantList given = strings()->property("colours").toList();
    for (const QVariant& entry : given) {
        found.append(entry.value<QColor>());
    }

    return found;
}

void TestStringsView::drawsTheStringsTheSceneAsksFor() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(document.setValue(id, QStringLiteral("count"), 5));
    QVERIFY(document.setValue(id, QStringLiteral("waves"), 14.0));

    show(document);
    m_speakers->play();

    QQuickItem* item = strings();
    QVERIFY(item != nullptr);

    QTRY_COMPARE_WITH_TIMEOUT(carried().size(), 5, 3000);
    QCOMPARE(item->property("waves").toReal(), 14.0);
}

void TestStringsView::handsOverOneWaveForAllOfThem() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kStringsType)).isEmpty());

    show(document);
    m_speakers->play();

    QTRY_VERIFY_WITH_TIMEOUT(!carried().isEmpty(), 3000);

    // Every string is handed the same wave, which is what keeps a set of
    // them from crossing each other.
    const QVariantList given = carried();
    const qreal phaseOne = given.first().toMap().value(QStringLiteral("phaseOne")).toReal();
    const qreal phaseTwo = given.first().toMap().value(QStringLiteral("phaseTwo")).toReal();

    for (const QVariant& entry : given) {
        QCOMPARE(entry.toMap().value(QStringLiteral("phaseOne")).toReal(), phaseOne);
        QCOMPARE(entry.toMap().value(QStringLiteral("phaseTwo")).toReal(), phaseTwo);
    }

    // And the wave travels, so the pattern keeps moving.
    QTRY_VERIFY_WITH_TIMEOUT(
        carried().first().toMap().value(QStringLiteral("phaseOne")).toReal() != phaseOne, 3000);
}

void TestStringsView::drawsEveryModeTheSchemaOffers_data() {
    QTest::addColumn<QString>("mode");

    const lw::style::LayerSchema* layer =
        lw::style::styleSchema().layer(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(layer != nullptr);

    const lw::style::PropertySpec* spec = layer->property(QStringLiteral("stringMode"));
    QVERIFY(spec != nullptr);
    QCOMPARE(spec->options.size(), 4);

    for (const QString& mode : spec->options) {
        QTest::newRow(qPrintable(mode)) << mode;
    }
}

void TestStringsView::drawsEveryModeTheSchemaOffers() {
    QFETCH(QString, mode);

    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(document.setValue(id, QStringLiteral("stringMode"), mode) ||
            mode == QStringLiteral("ribbon"));

    show(document);
    m_speakers->play();

    // Whatever the mode, every string is given a size and the music moves
    // them: a mode the engine does not know would leave them all at zero.
    QTRY_VERIFY_WITH_TIMEOUT(
        carried().first().toMap().value(QStringLiteral("amplitude")).toReal() > 0.0, 3000);

    const QVariantList given = carried();
    QCOMPARE(given.size(), 3);

    const qreal top = given.at(0).toMap().value(QStringLiteral("amplitude")).toReal();
    const qreal bottom = given.at(2).toMap().value(QStringLiteral("amplitude")).toReal();

    if (mode == QStringLiteral("bell")) {
        // A bell's size is a constant; what the music moves is its outline.
        QCOMPARE(bottom, top);
        QTRY_VERIFY_WITH_TIMEOUT(carried()
                                         .first()
                                         .toMap()
                                         .value(QStringLiteral("outline"))
                                         .toList()
                                         .value(0)
                                         .toReal() > 0.0,
                                 3000);
    } else if (mode == QStringLiteral("ribbon")) {
        QCOMPARE(bottom, top);
    } else if (mode == QStringLiteral("fan")) {
        QVERIFY2(bottom < top, qPrintable(QString::number(bottom)));
    }

    // And each one is fainter than the one above it, whatever the mode.
    QVERIFY(given.at(2).toMap().value(QStringLiteral("fade")).toReal() <
            given.at(0).toMap().value(QStringLiteral("fade")).toReal());
}

void TestStringsView::standsStillWhenNothingIsPlaying() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kStringsType)).isEmpty());

    show(document);

    // Nothing is listening, so the strings are straight and the scene has
    // stopped being drawn.
    QTRY_VERIFY_WITH_TIMEOUT(!m_model->style()->isMoving(), 4000);

    for (const QVariant& entry : carried()) {
        QCOMPARE(entry.toMap().value(QStringLiteral("amplitude")).toReal(), 0.0);
    }
}

void TestStringsView::givesEveryStringAColourInEveryMode_data() {
    QTest::addColumn<QString>("mode");

    const lw::style::LayerSchema* layer =
        lw::style::styleSchema().layer(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(layer != nullptr);

    const lw::style::PropertySpec* spec = layer->property(QStringLiteral("colorMode"));
    QVERIFY(spec != nullptr);
    QVERIFY(spec->options.size() >= 6);

    for (const QString& mode : spec->options) {
        QTest::newRow(qPrintable(mode)) << mode;
    }
}

void TestStringsView::givesEveryStringAColourInEveryMode() {
    QFETCH(QString, mode);

    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(document.setValue(id, QStringLiteral("count"), 4));
    QVERIFY(document.setValue(id, QStringLiteral("colorMode"), mode) ||
            mode == QStringLiteral("white"));

    show(document);
    m_speakers->play();

    QTRY_COMPARE_WITH_TIMEOUT(colours().size(), 4, 3000);

    // Whatever the mode, every string ends up with a colour you can see:
    // a mode nobody worked out leaves the set invisible, which looks
    // exactly like a set that is not there.
    for (const QColor& colour : colours()) {
        QVERIFY2(colour.isValid(), qPrintable(mode));
        QVERIFY2(colour.alphaF() > 0.9, qPrintable(mode + QStringLiteral(": ") + colour.name()));
    }
}

void TestStringsView::paintsThemWhiteUntilSomebodySaysOtherwise() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kStringsType)).isEmpty());

    show(document);
    m_speakers->play();

    QTRY_VERIFY_WITH_TIMEOUT(!colours().isEmpty(), 3000);

    for (const QColor& colour : colours()) {
        QCOMPARE(colour.rgb(), QColor(Qt::white).rgb());
    }
}

void TestStringsView::takesTheOneColourItWasGiven() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(document.setValue(id, QStringLiteral("colorMode"), QStringLiteral("single")));
    QVERIFY(document.setValue(id, QStringLiteral("color"), QStringLiteral("#ff8844")));

    show(document);
    m_speakers->play();

    QTRY_VERIFY_WITH_TIMEOUT(!colours().isEmpty(), 3000);

    // One colour means one colour: every string the same, and the one
    // that was asked for.
    for (const QColor& colour : colours()) {
        QCOMPARE(colour.rgb(), QColor(QStringLiteral("#ff8844")).rgb());
    }
}

void TestStringsView::givesEachStringItsOwnColourFromThePalette() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(document.setValue(id, QStringLiteral("count"), 4));
    QVERIFY(document.setValue(id, QStringLiteral("colorMode"), QStringLiteral("palette")));

    show(document);
    m_speakers->play();

    QTRY_COMPARE_WITH_TIMEOUT(colours().size(), 4, 3000);

    // A set rather than one colour repeated, and nothing in it is white:
    // the palette is the whole point of asking for it.
    const QList<QColor> given = colours();
    for (int string = 0; string < given.size(); ++string) {
        QVERIFY2(given.at(string).rgb() != QColor(Qt::white).rgb(),
                 qPrintable(QString::number(string)));

        for (int other = string + 1; other < given.size(); ++other) {
            QVERIFY2(given.at(string).rgb() != given.at(other).rgb(),
                     qPrintable(given.at(string).name()));
        }
    }
}

void TestStringsView::runsTheColourAlongTheStringWhenAskedForAGradient() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(document.setValue(id, QStringLiteral("colorMode"), QStringLiteral("gradient")));
    QVERIFY(document.setValue(id, QStringLiteral("color"), QStringLiteral("#66ccff")));
    QVERIFY(document.setValue(id, QStringLiteral("colorTo"), QStringLiteral("#ffcc66")));

    show(document);
    m_speakers->play();

    QQuickItem* item = strings();
    QVERIFY(item != nullptr);

    QTRY_VERIFY_WITH_TIMEOUT(item->property("gradient").toBool(), 3000);
    QCOMPARE(item->property("colorTo").value<QColor>().rgb(),
             QColor(QStringLiteral("#ffcc66")).rgb());

    // The colour the string starts from is the one it was given; the
    // other end is where it arrives, which the item works out along it.
    for (const QColor& colour : colours()) {
        QCOMPARE(colour.rgb(), QColor(QStringLiteral("#66ccff")).rgb());
    }
}

void TestStringsView::spreadsTheColoursWhenEachStringHasItsOwn() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(document.setValue(id, QStringLiteral("count"), 4));
    QVERIFY(document.setValue(id, QStringLiteral("colorMode"), QStringLiteral("single")));
    QVERIFY(document.setValue(id, QStringLiteral("color"), QStringLiteral("#66ccff")));
    QVERIFY(document.setValue(id, QStringLiteral("perString"), true));

    show(document);
    m_speakers->play();

    QTRY_COMPARE_WITH_TIMEOUT(colours().size(), 4, 3000);

    // The same colour, a little way round the wheel either side of it:
    // near enough to read as one idea, far enough to tell apart.
    const QList<QColor> given = colours();
    QVERIFY2(given.first().rgb() != given.last().rgb(), qPrintable(given.first().name()));

    for (const QColor& colour : given) {
        QVERIFY2(std::abs(colour.lightnessF() - QColor(QStringLiteral("#66ccff")).lightnessF()) <
                     0.1,
                 qPrintable(colour.name()));
    }
}

void TestStringsView::turnsTheColoursOverTimeWhenAskedTo() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(document.setValue(id, QStringLiteral("colorMode"), QStringLiteral("single")));
    QVERIFY(document.setValue(id, QStringLiteral("color"), QStringLiteral("#66ccff")));
    QVERIFY(document.setValue(id, QStringLiteral("cycleColors"), true));

    show(document);
    m_speakers->play();

    QTRY_VERIFY_WITH_TIMEOUT(!colours().isEmpty(), 3000);

    const QRgb started = colours().first().rgb();
    QTRY_VERIFY_WITH_TIMEOUT(colours().first().rgb() != started, 6000);

    // Round the wheel rather than off into grey: it is the same colour
    // the whole way round, pointing somewhere else.
    QVERIFY2(colours().first().saturationF() > 0.2, qPrintable(colours().first().name()));
}

void TestStringsView::keepsTheSwingInsideTheHeightItWasGiven() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(document.setValue(id, QStringLiteral("amplitude"), 0.18));
    QVERIFY(document.setValue(id, QStringLiteral("maxHeight"), 0.05));

    show(document);
    m_speakers->play();

    QTRY_VERIFY_WITH_TIMEOUT(
        carried().first().toMap().value(QStringLiteral("amplitude")).toReal() > 0.0, 3000);

    // However loud the music gets, the set stays inside the height it was
    // given, which is what keeps it off the words.
    for (int step = 0; step < 20; ++step) {
        QTest::qWait(30);

        for (const QVariant& entry : carried()) {
            const qreal swing = entry.toMap().value(QStringLiteral("amplitude")).toReal();
            QVERIFY2(swing <= 0.05 + 1e-9, qPrintable(QString::number(swing)));
        }
    }
}

QTEST_MAIN(TestStringsView)
#include "tst_strings_view.moc"
